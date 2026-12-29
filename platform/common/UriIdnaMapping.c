#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/cxcore.h"
#include "System/UriIdnaMappingData.h"
#include "System/UriIdnaValidationData.h"
#include "System/UriNfcData.h"
#include "System/Utf8.h"

#define CX_UNICODE_S_BASE 0xAC00u
#define CX_UNICODE_L_BASE 0x1100u
#define CX_UNICODE_V_BASE 0x1161u
#define CX_UNICODE_T_BASE 0x11A7u
#define CX_UNICODE_L_COUNT 19u
#define CX_UNICODE_V_COUNT 21u
#define CX_UNICODE_T_COUNT 28u
#define CX_UNICODE_N_COUNT (CX_UNICODE_V_COUNT * CX_UNICODE_T_COUNT)
#define CX_UNICODE_S_COUNT (CX_UNICODE_L_COUNT * CX_UNICODE_N_COUNT)

static int cx_uri_points_reserve(uint32_t **points, size_t *capacity,
    size_t required) {
    size_t next_capacity = *capacity;
    size_t maximum_capacity = SIZE_MAX / sizeof(uint32_t);
    uint32_t *resized;
    if (required > maximum_capacity) return 0;
    if (required <= next_capacity) return 1;
    if (next_capacity == 0u) next_capacity = 8u;
    while (next_capacity < required) {
        if (next_capacity > maximum_capacity / 2u) {
            next_capacity = required;
            break;
        }
        next_capacity *= 2u;
    }
    resized = (uint32_t *)realloc(*points, next_capacity * sizeof(uint32_t));
    if (resized == NULL) return 0;
    *points = resized;
    *capacity = next_capacity;
    return 1;
}

static uint8_t cx_uri_nfc_combining_class(uint32_t scalar) {
    uint32_t low = 0u;
    uint32_t high = CX_URI_NFC_CCC_COUNT;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        if (scalar < cx_uri_nfc_ccc[middle].scalar) high = middle;
        else if (scalar > cx_uri_nfc_ccc[middle].scalar) low = middle + 1u;
        else return cx_uri_nfc_ccc[middle].ccc;
    }
    return 0u;
}

static const struct cx_uri_nfc_decomposition_entry *cx_uri_nfc_decomposition(
    uint32_t scalar) {
    uint32_t low = 0u;
    uint32_t high = CX_URI_NFC_DECOMPOSITION_COUNT;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        const struct cx_uri_nfc_decomposition_entry *entry =
            &cx_uri_nfc_decompositions[middle];
        if (scalar < entry->scalar) high = middle;
        else if (scalar > entry->scalar) low = middle + 1u;
        else return entry;
    }
    return NULL;
}

static int cx_uri_nfc_append_decomposed(uint32_t scalar, uint32_t **output,
    size_t *count, size_t *capacity) {
    if (scalar >= CX_UNICODE_S_BASE &&
        scalar < CX_UNICODE_S_BASE + CX_UNICODE_S_COUNT) {
        uint32_t index = scalar - CX_UNICODE_S_BASE;
        uint32_t leading = CX_UNICODE_L_BASE + index / CX_UNICODE_N_COUNT;
        uint32_t vowel = CX_UNICODE_V_BASE +
            (index % CX_UNICODE_N_COUNT) / CX_UNICODE_T_COUNT;
        uint32_t trailing = index % CX_UNICODE_T_COUNT;
        if (!cx_uri_nfc_append_decomposed(leading, output, count, capacity) ||
            !cx_uri_nfc_append_decomposed(vowel, output, count, capacity)) return 0;
        return trailing == 0u || cx_uri_nfc_append_decomposed(
            CX_UNICODE_T_BASE + trailing, output, count, capacity);
    }

    const struct cx_uri_nfc_decomposition_entry *entry =
        cx_uri_nfc_decomposition(scalar);
    if (entry == NULL) {
        if (!cx_uri_points_reserve(output, capacity, *count + 1u)) return 0;
        (*output)[(*count)++] = scalar;
        return 1;
    }
    if (!cx_uri_nfc_append_decomposed(entry->first, output, count, capacity))
        return 0;
    return entry->length == 1u || cx_uri_nfc_append_decomposed(
        entry->second, output, count, capacity);
}

static uint32_t cx_uri_nfc_compose_pair(uint32_t first, uint32_t second) {
    if (first >= CX_UNICODE_L_BASE &&
        first < CX_UNICODE_L_BASE + CX_UNICODE_L_COUNT &&
        second >= CX_UNICODE_V_BASE &&
        second < CX_UNICODE_V_BASE + CX_UNICODE_V_COUNT) {
        return CX_UNICODE_S_BASE + ((first - CX_UNICODE_L_BASE) *
            CX_UNICODE_V_COUNT + second - CX_UNICODE_V_BASE) * CX_UNICODE_T_COUNT;
    }
    if (first >= CX_UNICODE_S_BASE &&
        first < CX_UNICODE_S_BASE + CX_UNICODE_S_COUNT &&
        (first - CX_UNICODE_S_BASE) % CX_UNICODE_T_COUNT == 0u &&
        second > CX_UNICODE_T_BASE &&
        second < CX_UNICODE_T_BASE + CX_UNICODE_T_COUNT) {
        return first + second - CX_UNICODE_T_BASE;
    }

    uint32_t low = 0u;
    uint32_t high = CX_URI_NFC_COMPOSITION_COUNT;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        const struct cx_uri_nfc_composition_entry *entry =
            &cx_uri_nfc_compositions[middle];
        if (first < entry->first ||
            (first == entry->first && second < entry->second)) {
            high = middle;
        } else if (first > entry->first || second > entry->second) {
            low = middle + 1u;
        } else {
            return entry->composed;
        }
    }
    return 0u;
}

static int cx_uri_nfc_normalize(uint32_t **points, size_t *point_count,
    size_t *point_capacity) {
    uint32_t *decomposed = NULL;
    size_t decomposed_capacity = 0u;
    size_t decomposed_count = 0u;
    size_t index;
    if (*point_count != 0u &&
        !cx_uri_points_reserve(&decomposed, &decomposed_capacity,
            *point_count)) return 0;
    for (index = 0u; index < *point_count; ++index) {
        if (!cx_uri_nfc_append_decomposed((*points)[index], &decomposed,
                &decomposed_count, &decomposed_capacity)) {
            free(decomposed);
            return 0;
        }
    }

    // Canonical ordering: stable insertion by combining class within a segment.
    for (index = 1u; index < decomposed_count; ++index) {
        uint8_t current_class = cx_uri_nfc_combining_class(decomposed[index]);
        size_t position = index;
        while (current_class != 0u && position > 0u) {
            uint8_t previous_class = cx_uri_nfc_combining_class(
                decomposed[position - 1u]);
            if (previous_class == 0u || previous_class <= current_class) break;
            uint32_t temporary = decomposed[position - 1u];
            decomposed[position - 1u] = decomposed[position];
            decomposed[position] = temporary;
            --position;
        }
    }

    if (decomposed_count != 0u) {
        size_t output_count = 1u;
        size_t starter_position = 0u;
        uint32_t starter = decomposed[0];
        uint8_t previous_class = cx_uri_nfc_combining_class(starter);
        for (index = 1u; index < decomposed_count; ++index) {
            uint32_t scalar = decomposed[index];
            uint8_t current_class = cx_uri_nfc_combining_class(scalar);
            uint32_t composite = (previous_class == 0u ||
                previous_class < current_class)
                ? cx_uri_nfc_compose_pair(starter, scalar) : 0u;
            if (composite != 0u) {
                decomposed[starter_position] = composite;
                starter = composite;
            } else {
                if (current_class == 0u) {
                    starter_position = output_count;
                    starter = scalar;
                }
                decomposed[output_count++] = scalar;
                previous_class = current_class;
            }
        }
        free(*points);
        *points = decomposed;
        *point_capacity = decomposed_capacity;
        *point_count = output_count;
    } else {
        free(*points);
        *points = decomposed;
        *point_capacity = decomposed_capacity;
        *point_count = 0u;
    }
    return 1;
}

static uint8_t cx_uri_idna_property(
    const struct cx_uri_idna_property_entry *entries, uint32_t entry_count,
    uint32_t scalar) {
    uint32_t low = 0u;
    uint32_t high = entry_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        if (scalar < entries[middle].start) high = middle;
        else if (scalar > entries[middle].end) low = middle + 1u;
        else return entries[middle].property;
    }
    return 0u;
}

static uint8_t cx_uri_idna_bidi_class(uint32_t scalar) {
    uint8_t value = cx_uri_idna_property(cx_uri_idna_bidi,
        CX_URI_IDNA_BIDI_COUNT, scalar);
    return value == 0u ? CX_URI_BIDI_L : value;
}

static uint8_t cx_uri_idna_joining_type(uint32_t scalar) {
    return cx_uri_idna_property(cx_uri_idna_joining,
        CX_URI_IDNA_JOINING_COUNT, scalar);
}

static uint8_t cx_uri_idna_script(uint32_t scalar) {
    return cx_uri_idna_property(cx_uri_idna_scripts,
        CX_URI_IDNA_SCRIPT_COUNT, scalar);
}

static int cx_uri_idna_contexto_valid(const uint32_t *points, size_t start,
    size_t end, size_t index) {
    uint32_t scalar = points[index];
    size_t cursor;
    if (scalar == 0x00B7u) {
        return index > start && index + 1u < end &&
            points[index - 1u] == (uint32_t)'l' &&
            points[index + 1u] == (uint32_t)'l';
    }
    if (scalar == 0x0375u) {
        return index + 1u < end && cx_uri_idna_script(points[index + 1u]) ==
            CX_URI_SCRIPT_GREEK;
    }
    if (scalar == 0x05F3u || scalar == 0x05F4u) {
        return index > start && cx_uri_idna_script(points[index - 1u]) ==
            CX_URI_SCRIPT_HEBREW;
    }
    if (scalar == 0x30FBu) {
        for (cursor = start; cursor < end; ++cursor) {
            uint8_t script = cx_uri_idna_script(points[cursor]);
            if (script == CX_URI_SCRIPT_HAN ||
                script == CX_URI_SCRIPT_HIRAGANA ||
                script == CX_URI_SCRIPT_KATAKANA) return 1;
        }
        return 0;
    }
    if (scalar >= 0x0660u && scalar <= 0x0669u) {
        for (cursor = start; cursor < end; ++cursor) {
            if (points[cursor] >= 0x06F0u && points[cursor] <= 0x06F9u)
                return 0;
        }
    } else if (scalar >= 0x06F0u && scalar <= 0x06F9u) {
        for (cursor = start; cursor < end; ++cursor) {
            if (points[cursor] >= 0x0660u && points[cursor] <= 0x0669u)
                return 0;
        }
    }
    return 1;
}

static int cx_uri_idna_contextj_valid(const uint32_t *points, size_t start,
    size_t end, size_t index) {
    uint32_t scalar = points[index];
    if (scalar == 0x200Du) {
        return index > start && cx_uri_nfc_combining_class(
            points[index - 1u]) == 9u;
    }
    if (scalar == 0x200Cu) {
        size_t before = index;
        size_t after = index + 1u;
        if (before > start && cx_uri_nfc_combining_class(
                points[before - 1u]) == 9u) return 1;
        while (before > start) {
            uint8_t joining;
            --before;
            joining = cx_uri_idna_joining_type(points[before]);
            if (joining == CX_URI_JOINING_T) continue;
            if (joining != CX_URI_JOINING_L && joining != CX_URI_JOINING_D)
                return 0;
            break;
        }
        if (before == start && cx_uri_idna_joining_type(points[before]) !=
                CX_URI_JOINING_L && cx_uri_idna_joining_type(points[before]) !=
                CX_URI_JOINING_D) return 0;
        while (after < end) {
            uint8_t joining = cx_uri_idna_joining_type(points[after]);
            if (joining == CX_URI_JOINING_T) {
                ++after;
                continue;
            }
            return joining == CX_URI_JOINING_R || joining == CX_URI_JOINING_D;
        }
    }
    return 0;
}

static int cx_uri_idna_bidi_label_valid(const uint32_t *points, size_t start,
    size_t end) {
    uint8_t first = cx_uri_idna_bidi_class(points[start]);
    uint8_t last = first;
    int has_en = first == CX_URI_BIDI_EN;
    int has_an = first == CX_URI_BIDI_AN;
    size_t index;

    for (index = start; index < end; ++index) {
        uint8_t bidi = cx_uri_idna_bidi_class(points[index]);
        if (bidi == CX_URI_BIDI_EN) has_en = 1;
        if (bidi == CX_URI_BIDI_AN) has_an = 1;
        if (bidi != CX_URI_BIDI_NSM) last = bidi;
    }

    if (first == CX_URI_BIDI_R || first == CX_URI_BIDI_AL) {
        if (last != CX_URI_BIDI_R && last != CX_URI_BIDI_AL &&
            last != CX_URI_BIDI_EN && last != CX_URI_BIDI_AN) return 0;
        if (has_en && has_an) return 0;
        for (index = start; index < end; ++index) {
            uint8_t bidi = cx_uri_idna_bidi_class(points[index]);
            if (bidi != CX_URI_BIDI_R && bidi != CX_URI_BIDI_AL &&
                bidi != CX_URI_BIDI_AN && bidi != CX_URI_BIDI_EN &&
                bidi != CX_URI_BIDI_ES && bidi != CX_URI_BIDI_CS &&
                bidi != CX_URI_BIDI_ET && bidi != CX_URI_BIDI_ON &&
                bidi != CX_URI_BIDI_BN && bidi != CX_URI_BIDI_NSM) return 0;
        }
    } else {
        if (first != CX_URI_BIDI_L ||
            (last != CX_URI_BIDI_L && last != CX_URI_BIDI_EN)) return 0;
        for (index = start; index < end; ++index) {
            uint8_t bidi = cx_uri_idna_bidi_class(points[index]);
            if (bidi != CX_URI_BIDI_L && bidi != CX_URI_BIDI_EN &&
                bidi != CX_URI_BIDI_ES && bidi != CX_URI_BIDI_CS &&
                bidi != CX_URI_BIDI_ET && bidi != CX_URI_BIDI_ON &&
                bidi != CX_URI_BIDI_BN && bidi != CX_URI_BIDI_NSM) return 0;
        }
    }
    return 1;
}

static int cx_uri_idna_validate_labels(const uint32_t *points,
    size_t point_count) {
    size_t start = 0u;
    size_t index;
    int bidi_domain = 0;

    for (index = 0u; index < point_count; ++index) {
        uint8_t bidi = cx_uri_idna_bidi_class(points[index]);
        if (bidi == CX_URI_BIDI_R || bidi == CX_URI_BIDI_AL ||
            bidi == CX_URI_BIDI_AN) bidi_domain = 1;
    }

    for (index = 0u; index <= point_count; ++index) {
        if (index == point_count || points[index] == (uint32_t)'.') {
            size_t label_index;
            if (index > start) {
                // UTS #46 requires General_Category=Mark to be rejected here;
                // some marks have canonical combining class zero.
                if (cx_uri_idna_property(cx_uri_idna_marks,
                        CX_URI_IDNA_MARK_COUNT, points[start]) != 0u) return 0;
                for (label_index = start; label_index < index; ++label_index) {
                    if (points[label_index] == 0x200Cu ||
                        points[label_index] == 0x200Du) {
                        if (!cx_uri_idna_contextj_valid(points, start, index,
                                label_index)) return 0;
                    }
                    if (!cx_uri_idna_contexto_valid(points, start, index,
                            label_index)) return 0;
                }
                if (bidi_domain && !cx_uri_idna_bidi_label_valid(points, start,
                        index)) return 0;
            }
            start = index + 1u;
        }
    }
    return 1;
}

static const struct cx_uri_idna_mapping_entry *cx_uri_idna_lookup(
    uint32_t scalar) {
    uint32_t low = 0u;
    uint32_t high = CX_URI_IDNA_ENTRY_COUNT;

    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        const struct cx_uri_idna_mapping_entry *entry =
            &cx_uri_idna_entries[middle];
        if (scalar < entry->start) {
            high = middle;
        } else if (scalar > entry->end) {
            low = middle + 1u;
        } else {
            return entry;
        }
    }
    return NULL;
}

CX_API struct cxcore_System_Nullable cxcore_System_Uri_MapIdnaMappings(
    const struct cxcore_System_String *host) {
    cx_uint input_length;
    cx_uint index;
    size_t point_capacity;
    size_t point_count = 0u;
    size_t byte_length = 0u;
    uint32_t *points = NULL;
    cx_byte *temporary_bytes = NULL;
    cx_byte *managed_bytes = NULL;
    struct cxcore_System_String *result;

    if (host == NULL) return (struct cxcore_System_Nullable){0};
    input_length = cxcore_System_String_Length___const_get(host);
    if (input_length == 0u) {
        return cx_nullable_wrap_payload((cx_ptr)
            cxcore_System_String_Empty___const_get());
    }
#if SIZE_MAX <= UINT32_MAX
    if ((size_t)input_length > SIZE_MAX / sizeof(uint32_t)) {
        return (struct cxcore_System_Nullable){0};
    }
#endif
    point_capacity = input_length > 255u ? 255u : (size_t)input_length;
    points = (uint32_t *)malloc(point_capacity * sizeof(uint32_t));
    if (points == NULL) return (struct cxcore_System_Nullable){0};

    for (index = 0u; index < input_length; ++index) {
        cx_uint scalar = (cx_uint)cxcore_System_String_Item___const_get(
            host, index);
        const struct cx_uri_idna_mapping_entry *entry =
            cx_uri_idna_lookup(scalar);

        if (entry == NULL) {
            if (!cx_uri_points_reserve(&points, &point_capacity,
                    point_count + 1u)) {
                free(points);
                return (struct cxcore_System_Nullable){0};
            }
            points[point_count++] = (uint32_t)scalar;
        } else if (entry->status == CX_URI_IDNA_DISALLOWED) {
            free(points);
            return (struct cxcore_System_Nullable){0};
        } else if (entry->status == CX_URI_IDNA_IGNORED) {
            continue;
        } else if (entry->status == CX_URI_IDNA_MAPPED) {
            size_t mapping_length = entry->mapping_length;
            if (mapping_length > SIZE_MAX - point_count ||
                !cx_uri_points_reserve(&points, &point_capacity,
                    point_count + mapping_length)) {
                free(points);
                return (struct cxcore_System_Nullable){0};
            }
            memcpy(points + point_count,
                cx_uri_idna_mapping_points + entry->mapping_offset,
                mapping_length * sizeof(uint32_t));
            point_count += mapping_length;
        } else {
            // Nontransitional processing preserves deviation characters.
            if (!cx_uri_points_reserve(&points, &point_capacity,
                    point_count + 1u)) {
                free(points);
                return (struct cxcore_System_Nullable){0};
            }
            points[point_count++] = (uint32_t)scalar;
        }
    }

    if (!cx_uri_nfc_normalize(&points, &point_count, &point_capacity)) {
        free(points);
        return (struct cxcore_System_Nullable){0};
    }
    // Every normalized scalar needs at least one ASCII output byte. Punycode
    // adds a prefix for non-ASCII labels, so larger domains cannot fit.
    if (point_count > 254u) {
        free(points);
        return (struct cxcore_System_Nullable){0};
    }
    if (!cx_uri_idna_validate_labels(points, point_count)) {
        free(points);
        return (struct cxcore_System_Nullable){0};
    }

    for (size_t point_index = 0u; point_index < point_count; ++point_index) {
        cx_byte encoded[4];
        size_t encoded_length = cx_utf8_encode(points[point_index], encoded);
        if (encoded_length == 0u || encoded_length > SIZE_MAX - byte_length) {
            free(points);
            return (struct cxcore_System_Nullable){0};
        }
        byte_length += encoded_length;
    }
    if (byte_length > UINT_MAX) {
        free(points);
        return (struct cxcore_System_Nullable){0};
    }
    if (byte_length != 0u) {
        temporary_bytes = (cx_byte *)malloc(byte_length);
        if (temporary_bytes == NULL) {
            free(points);
            return (struct cxcore_System_Nullable){0};
        }
    }

    size_t byte_offset = 0u;
    for (size_t point_index = 0u; point_index < point_count; ++point_index) {
        cx_byte encoded[4];
        size_t encoded_length = cx_utf8_encode(points[point_index], encoded);
        memcpy(temporary_bytes + byte_offset, encoded, encoded_length);
        byte_offset += encoded_length;
    }
    free(points);

    if (byte_length == 0u) {
        free(temporary_bytes);
        return cx_nullable_wrap_payload((cx_ptr)
            cxcore_System_String_Empty___const_get());
    }
    managed_bytes = (cx_byte *)cxcore_System_Memory_Alloc((cx_uint)byte_length);
    memcpy(managed_bytes, temporary_bytes, byte_length);
    free(temporary_bytes);
    result = (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
        (cx_uint)sizeof(*result));
    cxcore_System_String___constructor__2(result, (cx_uint)byte_length,
        managed_bytes);
    return cx_nullable_wrap_payload((cx_ptr)result);
}
