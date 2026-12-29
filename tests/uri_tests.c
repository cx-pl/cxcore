#include "cxcore.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void cxcore_System_String___constructor__2(
    struct cxcore_System_String *value, cx_uint length, cx_ptr data);

static struct cxcore_System_String *make_string(const char *text) {
    cx_uint length = (cx_uint)strlen(text);
    struct cxcore_System_String *value =
        (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
            cxcore_System_String___typeinfo.Size);
    cxcore_System_String___constructor__2(value, length, (cx_ptr)text);
    return value;
}

static struct cxcore_System_String *make_string_copy(const char *text) {
    cx_uint length = (cx_uint)strlen(text);
    cx_byte *bytes = (cx_byte *)cxcore_System_Memory_Alloc(length);
    struct cxcore_System_String *value =
        (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
            cxcore_System_String___typeinfo.Size);
    if (length != 0u) memcpy(bytes, text, length);
    cxcore_System_String___constructor__2(value, length, (cx_ptr)bytes);
    return value;
}

static struct cxcore_System_String *make_string_from_chars(
    const cx_char *text, cx_uint length) {
    cx_byte *bytes = (cx_byte *)cxcore_System_Memory_Alloc(length * 4u);
    cx_uint byte_length = 0u;
    struct cxcore_System_String *value =
        (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
            cxcore_System_String___typeinfo.Size);
    for (cx_uint index = 0u; index < length; index += 1u) {
        cx_uint scalar = (cx_uint)text[index];
        if (scalar <= 0x7Fu) {
            bytes[byte_length++] = (cx_byte)scalar;
        } else if (scalar <= 0x7FFu) {
            bytes[byte_length++] = (cx_byte)(0xC0u | (scalar >> 6));
            bytes[byte_length++] = (cx_byte)(0x80u | (scalar & 0x3Fu));
        } else if (scalar <= 0xFFFFu) {
            bytes[byte_length++] = (cx_byte)(0xE0u | (scalar >> 12));
            bytes[byte_length++] = (cx_byte)(0x80u | ((scalar >> 6) & 0x3Fu));
            bytes[byte_length++] = (cx_byte)(0x80u | (scalar & 0x3Fu));
        } else {
            assert(scalar <= 0x10FFFFu);
            bytes[byte_length++] = (cx_byte)(0xF0u | (scalar >> 18));
            bytes[byte_length++] = (cx_byte)(0x80u | ((scalar >> 12) & 0x3Fu));
            bytes[byte_length++] = (cx_byte)(0x80u | ((scalar >> 6) & 0x3Fu));
            bytes[byte_length++] = (cx_byte)(0x80u | (scalar & 0x3Fu));
        }
    }
    cxcore_System_String___constructor__2(value, byte_length, (cx_ptr)bytes);
    return value;
}

static struct cxcore_System_Uri *make_uri(const char *text) {
    struct cxcore_System_Uri *value =
        (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
            cxcore_System_Uri___typeinfo.Size);
    cxcore_System_Uri___constructor(value, make_string(text));
    return value;
}

static struct cxcore_System_Uri *make_uri_from_chars(
    const cx_char *text, cx_uint length) {
    struct cxcore_System_Uri *value =
        (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
            cxcore_System_Uri___typeinfo.Size);
    cxcore_System_Uri___constructor(value, make_string_from_chars(text, length));
    return value;
}

static int equals(const struct cxcore_System_String *value, const char *expected);
static char idna_last_uri_error[256];

static void assert_uri_rejected(const char *text) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)make_uri(text);
        cx_exception_pop(&frame);
        fprintf(stderr, "URI was accepted but should be rejected: [%s]\n", text);
        assert(0);
    } else {
        cx_exception_pop(&frame);
        struct cxcore_System_Exception *exception =
            (struct cxcore_System_Exception *)cx_exception_current();
        assert(exception != CX_NULL);
        assert(cxcore_System_Exception_Matches(exception,
            cxcore_System_ArgumentException___typeinfo));
        cx_exception_clear();
    }
}

static void assert_uri_chars_rejected(const cx_char *text, cx_uint length) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)make_uri_from_chars(text, length);
        cx_exception_pop(&frame);
        fprintf(stderr, "URI with scalar input was accepted but should be rejected\n");
        assert(0);
    } else {
        cx_exception_pop(&frame);
        struct cxcore_System_Exception *exception =
            (struct cxcore_System_Exception *)cx_exception_current();
        assert(exception != CX_NULL);
        assert(cxcore_System_Exception_Matches(exception,
            cxcore_System_ArgumentException___typeinfo));
        cx_exception_clear();
    }
}

static cx_uint append_repeated_scalar(cx_char *destination, cx_uint index,
    cx_char scalar, cx_uint count) {
    for (cx_uint offset = 0u; offset < count; offset += 1u) {
        destination[index++] = scalar;
    }
    return index;
}

static void assert_resolves(const char *reference, const char *expected) {
    struct cxcore_System_Uri *base = make_uri("http://a/b/c/d;p?q");
    struct cxcore_System_Uri *resolved =
        (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
            cxcore_System_Uri___typeinfo.Size);
    cxcore_System_Uri___constructor__2(resolved, base, make_string(reference));
    struct cxcore_System_String *actual = cxcore_System_Uri_ToString(resolved);
    if (!equals(actual, expected)) {
        fprintf(stderr, "URI reference failed: [%s], expected [%s]\n",
            reference, expected);
        fprintf(stderr, "actual [%.*s]\n", (int)actual->_length,
            (const char *)actual->_data);
        assert(equals(actual, expected));
    }
}

static int equals(const struct cxcore_System_String *value, const char *expected) {
    size_t length = strlen(expected);
    return value != NULL && value->_length == length &&
        (length == 0 || memcmp(value->_data, expected, length) == 0);
}

static int string_values_equal(const struct cxcore_System_String *left,
    const struct cxcore_System_String *right) {
    return left != NULL && right != NULL && left->_length == right->_length &&
        (left->_length == 0u ||
            memcmp(left->_data, right->_data, left->_length) == 0);
}

static int idna_status_is_clear(const char *status) {
    return status[0] == '\0' || strcmp(status, "[]") == 0;
}

static int idna_status_has_host_rule_error(const char *status) {
    for (size_t index = 0u; status[index] != '\0'; index += 1u) {
        if (status[index] == 'B' || status[index] == 'C' ||
            status[index] == 'P' || status[index] == 'U' ||
            status[index] == 'V') return 1;
    }
    return 0;
}

static int idna_status_has_dns_length_error(const char *status) {
    return strstr(status, "A4_1") != NULL || strstr(status, "A4_2") != NULL;
}

static int dns_ascii_has_length_error(const char *host) {
    size_t length = strlen(host);
    size_t domain_length = length;
    if (length > 0u && host[length - 1u] == '.') domain_length -= 1u;
    if (domain_length > 253u) return 1;
    size_t label_start = 0u;
    for (size_t index = 0u; index <= length; index += 1u) {
        if (index < length && host[index] != '.') continue;
        if (index - label_start > 63u) return 1;
        label_start = index + 1u;
    }
    return 0;
}

static int parse_hex_scalar(const char *text, size_t digits, cx_uint *scalar) {
    cx_uint value = 0u;
    for (size_t index = 0u; index < digits; index += 1u) {
        unsigned char character = (unsigned char)text[index];
        cx_uint digit;
        if (character >= '0' && character <= '9') digit = character - '0';
        else if (character >= 'a' && character <= 'f') digit = character - 'a' + 10u;
        else if (character >= 'A' && character <= 'F') digit = character - 'A' + 10u;
        else return 0;
        value = (value << 4) | digit;
    }
    *scalar = value;
    return 1;
}

static int append_utf8_scalar(char *output, size_t capacity, size_t *length,
    cx_uint scalar) {
    cx_byte encoded[4];
    size_t count;
    if (scalar == 0u || scalar > 0x10FFFFu ||
        (scalar >= 0xD800u && scalar <= 0xDFFFu)) return 0;
    if (scalar <= 0x7Fu) {
        encoded[0] = (cx_byte)scalar;
        count = 1u;
    } else if (scalar <= 0x7FFu) {
        encoded[0] = (cx_byte)(0xC0u | (scalar >> 6));
        encoded[1] = (cx_byte)(0x80u | (scalar & 0x3Fu));
        count = 2u;
    } else if (scalar <= 0xFFFFu) {
        encoded[0] = (cx_byte)(0xE0u | (scalar >> 12));
        encoded[1] = (cx_byte)(0x80u | ((scalar >> 6) & 0x3Fu));
        encoded[2] = (cx_byte)(0x80u | (scalar & 0x3Fu));
        count = 3u;
    } else {
        encoded[0] = (cx_byte)(0xF0u | (scalar >> 18));
        encoded[1] = (cx_byte)(0x80u | ((scalar >> 12) & 0x3Fu));
        encoded[2] = (cx_byte)(0x80u | ((scalar >> 6) & 0x3Fu));
        encoded[3] = (cx_byte)(0x80u | (scalar & 0x3Fu));
        count = 4u;
    }
    if (count >= capacity - *length) return 0;
    memcpy(output + *length, encoded, count);
    *length += count;
    output[*length] = '\0';
    return 1;
}

static int append_idna_mapping_scalars(char *output, size_t capacity,
    size_t *length, char *mapping, int *dns_label_safe) {
    char *cursor = mapping;
    int appended = 0;
    while (cursor != NULL && *cursor != '\0') {
        char *end;
        unsigned long scalar;
        while (*cursor == ' ' || *cursor == '\t') cursor += 1u;
        if (*cursor == '\0') break;
        scalar = strtoul(cursor, &end, 16);
        if (end == cursor || scalar > 0x10FFFFu ||
            !append_utf8_scalar(output, capacity, length,
                (cx_uint)scalar)) return 0;
        if (scalar < 0x80u && !((scalar >= 'a' && scalar <= 'z') ||
                (scalar >= 'A' && scalar <= 'Z') ||
                (scalar >= '0' && scalar <= '9') || scalar == '-' ||
                scalar == '.')) *dns_label_safe = 0;
        appended = 1;
        cursor = end;
        while (*cursor == ' ' || *cursor == '\t') cursor += 1u;
    }
    return appended;
}

static int decode_idna_column(const char *input, char *output,
    size_t capacity) {
    size_t length = 0u;
    output[0] = '\0';
    if (strcmp(input, "\"\"") == 0) return 1;
    for (size_t index = 0u; input[index] != '\0';) {
        if (input[index] != '\\') {
            size_t count = 1u;
            unsigned char lead = (unsigned char)input[index];
            if ((lead & 0xE0u) == 0xC0u) count = 2u;
            else if ((lead & 0xF0u) == 0xE0u) count = 3u;
            else if ((lead & 0xF8u) == 0xF0u) count = 4u;
            if (count >= capacity - length) return 0;
            memcpy(output + length, input + index, count);
            length += count;
            index += count;
            output[length] = '\0';
            continue;
        }
        cx_uint scalar;
        if (input[index + 1u] == 'u') {
            if (!parse_hex_scalar(input + index + 2u, 4u, &scalar)) return 0;
            index += 6u;
            if (scalar >= 0xD800u && scalar <= 0xDBFFu) {
                cx_uint low;
                if (input[index] != '\\' || input[index + 1u] != 'u' ||
                    !parse_hex_scalar(input + index + 2u, 4u, &low) ||
                    low < 0xDC00u || low > 0xDFFFu) return 0;
                scalar = 0x10000u + ((scalar - 0xD800u) << 10) +
                    (low - 0xDC00u);
                index += 6u;
            }
        } else if (input[index + 1u] == 'x' && input[index + 2u] == '{') {
            size_t end = index + 3u;
            while (isxdigit((unsigned char)input[end])) end += 1u;
            if (input[end] != '}' || end == index + 3u ||
                end - (index + 3u) > 6u ||
                !parse_hex_scalar(input + index + 3u,
                    end - (index + 3u), &scalar)) return 0;
            index = end + 1u;
        } else {
            return 0;
        }
        if (!append_utf8_scalar(output, capacity, &length, scalar)) return 0;
    }
    return 1;
}

static char *trim_idna_column(char *column) {
    while (*column == ' ' || *column == '\t') column += 1u;
    size_t length = strlen(column);
    while (length > 0u && (column[length - 1u] == ' ' ||
            column[length - 1u] == '\t' || column[length - 1u] == '\r' ||
            column[length - 1u] == '\n')) {
        column[--length] = '\0';
    }
    return column;
}

static int is_dns_ascii(const char *text) {
    size_t length = strlen(text);
    if (length == 0u) return 0;
    for (size_t index = 0u; index < length; index += 1u) {
        char value = text[index];
        if (!((value >= 'a' && value <= 'z') ||
                (value >= '0' && value <= '9') || value == '-' ||
                value == '.')) return 0;
        if (value == '.' &&
            (index == 0u || text[index - 1u] == '.')) return 0;
    }
    return 1;
}

static int is_uri_safe_dns_source(const char *source) {
    for (size_t index = 0u; source[index] != '\0'; index += 1u) {
        unsigned char value = (unsigned char)source[index];
        if (value < 0x20u || value == 0x7Fu || value == '/' ||
            value == ':' || value == '@' || value == '[' || value == ']' ||
            value == '%' || value == '?' || value == '#' || value == '\\') {
            return 0;
        }
    }
    return source[0] != '\0';
}

static struct cxcore_System_Uri *try_make_uri(const char *text) {
    struct cx_exception_frame frame;
    struct cxcore_System_Uri *volatile value = NULL;
    idna_last_uri_error[0] = '\0';
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        value = (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
            cxcore_System_Uri___typeinfo.Size);
        cxcore_System_Uri___constructor(value, make_string_copy(text));
        cx_exception_pop(&frame);
    } else {
        value = NULL;
        cx_exception_pop(&frame);
        const struct cxcore_System_Exception *exception =
            (const struct cxcore_System_Exception *)cx_exception_current();
        const struct cxcore_System_String *message =
            cxcore_System_Exception_Message___const_get(exception);
        if (message != NULL) {
            size_t length = message->_length;
            if (length >= sizeof(idna_last_uri_error))
                length = sizeof(idna_last_uri_error) - 1u;
            memcpy(idna_last_uri_error, message->_data, length);
            idna_last_uri_error[length] = '\0';
        }
        cx_exception_clear();
    }
    return (struct cxcore_System_Uri *)value;
}

static int parse_hex_range(char *text, uint32_t *start, uint32_t *end) {
    char *separator = strstr(text, "..");
    char *tail;
    unsigned long first;
    unsigned long last;
    if (separator != NULL) *separator = '\0';
    first = strtoul(text, &tail, 16);
    if (tail == text || *tail != '\0' || first > 0x10FFFFu) return 0;
    last = separator == NULL ? first : strtoul(separator + 2u, &tail, 16);
    if (separator != NULL && (tail == separator + 2u || *tail != '\0'))
        return 0;
    if (last < first || last > 0x10FFFFu) return 0;
    *start = (uint32_t)first;
    *end = (uint32_t)last;
    return 1;
}

static FILE *open_binary_file(const char *path) {
#if defined(_MSC_VER)
    FILE *file = NULL;
    if (fopen_s(&file, path, "rb") != 0) return NULL;
    return file;
#else
    return fopen(path, "rb");
#endif
}

static char *next_delimited_field(char **remaining, char delimiter) {
    char *field;
    char *separator;
    if (remaining == NULL || *remaining == NULL) return NULL;
    field = *remaining;
    separator = strchr(field, delimiter);
    if (separator == NULL) {
        *remaining = NULL;
    } else {
        *separator = '\0';
        *remaining = separator + 1u;
    }
    return field;
}

static int run_idna_leading_mark_properties(const char *unicode_data_path,
    const char *mapping_table_path) {
    const size_t scalar_count = 0x110000u;
    uint8_t *marks = (uint8_t *)calloc(scalar_count, sizeof(*marks));
    uint8_t *mapping_status =
        (uint8_t *)calloc(scalar_count, sizeof(*mapping_status));
    uint32_t *mapping_first =
        (uint32_t *)calloc(scalar_count, sizeof(*mapping_first));
    FILE *unicode_data = NULL;
    FILE *mapping_table = NULL;
    char line[2048];
    uint32_t pending_mark_start = 0u;
    int pending_mark_range = 0;
    int mapping_version_found = 0;
    size_t checked = 0u;
    size_t ignored_checked = 0u;
    size_t mapped_nonmark_checked = 0u;
    size_t mapped_property_checked = 0u;
    size_t ignored_property_checked = 0u;
    size_t mapped_disallowed_ascii_checked = 0u;
    size_t disallowed_property_checked = 0u;
    size_t failures = 0u;
    if (marks == NULL || mapping_status == NULL || mapping_first == NULL) {
        fputs("Could not allocate Unicode property vectors\n", stderr);
        failures += 1u;
        goto cleanup;
    }
    unicode_data = open_binary_file(unicode_data_path);
    if (unicode_data == NULL) {
        fprintf(stderr, "Could not open UnicodeData file: %s\n",
            unicode_data_path);
        failures += 1u;
        goto cleanup;
    }
    while (fgets(line, sizeof(line), unicode_data) != NULL) {
        char *remaining = line;
        char *scalar_text = next_delimited_field(&remaining, ';');
        char *name = next_delimited_field(&remaining, ';');
        char *category = next_delimited_field(&remaining, ';');
        char *end;
        unsigned long scalar;
        if (scalar_text == NULL || name == NULL || category == NULL) {
            fputs("Malformed UnicodeData row in leading-Mark test\n", stderr);
            failures += 1u;
            break;
        }
        scalar = strtoul(scalar_text, &end, 16);
        if (end == scalar_text || *end != '\0' || scalar >= scalar_count) {
            fprintf(stderr, "Malformed UnicodeData scalar: [%s]\n", scalar_text);
            failures += 1u;
            break;
        }
        if (strstr(name, ", First>") != NULL) {
            pending_mark_range = category[0] == 'M';
            pending_mark_start = (uint32_t)scalar;
        } else if (strstr(name, ", Last>") != NULL) {
            if (pending_mark_range) {
                for (uint32_t value = pending_mark_start;
                        value <= (uint32_t)scalar; value += 1u) {
                    marks[value] = 1u;
                }
            }
            pending_mark_range = 0;
        } else if (category[0] == 'M') {
            marks[scalar] = 1u;
        }
    }
    fclose(unicode_data);
    unicode_data = NULL;
    if (pending_mark_range) {
        fputs("UnicodeData contains an unmatched mark range\n", stderr);
        failures += 1u;
        goto cleanup;
    }

    mapping_table = open_binary_file(mapping_table_path);
    if (mapping_table == NULL) {
        fprintf(stderr, "Could not open IDNA mapping table: %s\n",
            mapping_table_path);
        failures += 1u;
        goto cleanup;
    }
    while (fgets(line, sizeof(line), mapping_table) != NULL) {
        char *comment = strchr(line, '#');
        char *remaining = line;
        char *range_text;
        char *status_text;
        char *mapping_text;
        char *cursor;
        uint32_t start;
        uint32_t end;
        uint32_t first_mapping = 0u;
        uint8_t status;
        if (strstr(line, "# Version: 18.0.0") != NULL)
            mapping_version_found = 1;
        if (comment != NULL) *comment = '\0';
        if (strspn(line, " \t\r\n") == strlen(line)) continue;
        range_text = next_delimited_field(&remaining, ';');
        status_text = next_delimited_field(&remaining, ';');
        mapping_text = next_delimited_field(&remaining, ';');
        if (range_text == NULL) continue;
        while (*range_text == ' ' || *range_text == '\t') range_text += 1u;
        cursor = range_text + strlen(range_text);
        while (cursor > range_text &&
                (cursor[-1] == ' ' || cursor[-1] == '\t')) *--cursor = '\0';
        if (status_text == NULL || !parse_hex_range(range_text, &start, &end)) {
            fprintf(stderr, "Malformed IDNA mapping row: [%s]\n", line);
            failures += 1u;
            break;
        }
        while (*status_text == ' ' || *status_text == '\t') status_text += 1u;
        cursor = status_text + strlen(status_text);
        while (cursor > status_text &&
                (cursor[-1] == ' ' || cursor[-1] == '\t')) *--cursor = '\0';
        if (strcmp(status_text, "valid") == 0) status = 1u;
        else if (strcmp(status_text, "mapped") == 0) status = 2u;
        else if (strcmp(status_text, "ignored") == 0) status = 3u;
        else if (strcmp(status_text, "disallowed") == 0) status = 4u;
        else if (strcmp(status_text, "deviation") == 0) status = 5u;
        else {
            fprintf(stderr, "Unknown IDNA mapping status: %s\n", status_text);
            failures += 1u;
            break;
        }
        if (status == 2u && mapping_text != NULL) {
            while (*mapping_text == ' ' || *mapping_text == '\t')
                mapping_text += 1u;
            first_mapping = (uint32_t)strtoul(mapping_text, &cursor, 16);
            if (cursor == mapping_text || first_mapping >= scalar_count) {
                fprintf(stderr, "Malformed IDNA mapping value: [%s]\n",
                    mapping_text);
                failures += 1u;
                break;
            }
        }
        for (uint32_t value = start; value <= end; value += 1u) {
            mapping_status[value] = status;
            mapping_first[value] = first_mapping;
        }
    }
    fclose(mapping_table);
    mapping_table = NULL;
    if (!mapping_version_found) {
        fputs("IDNA mapping data is not Unicode 18.0.0\n", stderr);
        failures += 1u;
        goto cleanup;
    }

    for (uint32_t scalar = 0u; scalar < scalar_count; scalar += 1u) {
        uint8_t status;
        int leading_mark_survives;
        int mapping_removes_leading_mark;
        char uri[128] = "https://";
        struct cxcore_System_Uri *parsed;
        size_t length;
        static const char suffix[] = "a.example/";
        if (marks[scalar] == 0u) continue;
        status = mapping_status[scalar];
        if (status == 0u) {
            if (failures < 20u) {
                fprintf(stderr, "Unicode Mark U+%04X is absent from the IDNA table\n",
                    scalar);
            }
            failures += 1u;
            continue;
        }
        leading_mark_survives = status == 1u || status == 4u || status == 5u ||
            (status == 2u && mapping_first[scalar] < scalar_count &&
                marks[mapping_first[scalar]] != 0u);
        mapping_removes_leading_mark = status == 3u ||
            (status == 2u && mapping_first[scalar] < scalar_count &&
                marks[mapping_first[scalar]] == 0u);
        if (!leading_mark_survives && !mapping_removes_leading_mark) continue;
        length = strlen(uri);
        if (!append_utf8_scalar(uri, sizeof(uri), &length, scalar) ||
            length + sizeof(suffix) > sizeof(uri)) {
            fprintf(stderr, "Could not encode Unicode Mark U+%04X\n",
                scalar);
            failures += 1u;
            continue;
        }
        memcpy(uri + length, suffix, sizeof(suffix));
        parsed = try_make_uri(uri);
        if (leading_mark_survives) {
            checked += 1u;
            if (parsed != NULL && failures < 20u) {
                fprintf(stderr,
                    "leading Unicode Mark U+%04X was accepted as a host label\n",
                    scalar);
            }
            if (parsed != NULL) {
                failures += 1u;
            }
        } else if (status == 3u) {
            ignored_checked += 1u;
            if (parsed == NULL || !equals(
                    cxcore_System_Uri_Host___const_get(parsed), "a.example")) {
                if (failures < 20u) {
                    fprintf(stderr,
                        "ignored Unicode Mark U+%04X did not map to a.example\n",
                        scalar);
                }
                failures += 1u;
            }
        } else {
            mapped_nonmark_checked += 1u;
            if (parsed == NULL || (scalar == 0x0345u && !equals(
                    cxcore_System_Uri_Host___const_get(parsed),
                    "xn--a-fmb.example"))) {
                if (failures < 20u) {
                    fprintf(stderr,
                        "mapped Unicode Mark U+%04X did not produce a valid host\n",
                        scalar);
                }
                failures += 1u;
            }
        }
    }
    if (checked != 2316u) {
        fprintf(stderr,
            "Expected 2316 Unicode 18 leading-Mark vectors, checked %zu\n",
            checked);
        failures += 1u;
    }
    if (ignored_checked != 263u || mapped_nonmark_checked != 1u) {
        fprintf(stderr,
            "Expected 263 ignored and 1 starter-mapped Mark, checked %zu and %zu\n",
            ignored_checked, mapped_nonmark_checked);
        failures += 1u;
    }
    mapping_table = open_binary_file(mapping_table_path);
    if (mapping_table == NULL) {
        fprintf(stderr, "Could not reopen IDNA mapping table: %s\n",
            mapping_table_path);
        failures += 1u;
        goto cleanup;
    }
    while (fgets(line, sizeof(line), mapping_table) != NULL) {
        char *comment = strchr(line, '#');
        char *remaining = line;
        char *range_text;
        char *status_text;
        char *mapping_text;
        char *cursor;
        uint32_t start;
        uint32_t end;
        uint8_t status;
        if (comment != NULL) *comment = '\0';
        if (strspn(line, " \t\r\n") == strlen(line)) continue;
        range_text = next_delimited_field(&remaining, ';');
        status_text = next_delimited_field(&remaining, ';');
        mapping_text = next_delimited_field(&remaining, ';');
        if (range_text == NULL || status_text == NULL) continue;
        while (*range_text == ' ' || *range_text == '\t') range_text += 1u;
        cursor = range_text + strlen(range_text);
        while (cursor > range_text &&
                (cursor[-1] == ' ' || cursor[-1] == '\t')) *--cursor = '\0';
        if (!parse_hex_range(range_text, &start, &end)) {
            fprintf(stderr, "Malformed IDNA property range: [%s]\n", line);
            failures += 1u;
            break;
        }
        while (*status_text == ' ' || *status_text == '\t') status_text += 1u;
        cursor = status_text + strlen(status_text);
        while (cursor > status_text &&
                (cursor[-1] == ' ' || cursor[-1] == '\t')) *--cursor = '\0';
        if (strcmp(status_text, "mapped") == 0) status = 2u;
        else if (strcmp(status_text, "ignored") == 0) status = 3u;
        else if (strcmp(status_text, "disallowed") == 0) status = 4u;
        else continue;
        if (status == 4u) {
            uint32_t candidates[2] = {start, end};
            size_t candidate_count = start == end ? 1u : 2u;
            for (size_t candidate = 0u; candidate < candidate_count;
                    candidate += 1u) {
                char uri[128] = "https://";
                static const char suffix[] = "a.example/";
                size_t length = strlen(uri);
                struct cxcore_System_Uri *parsed;
                if (candidates[candidate] >= 0xD800u &&
                    candidates[candidate] <= 0xDFFFu) continue;
                if (!append_utf8_scalar(uri, sizeof(uri), &length,
                        candidates[candidate]) ||
                    length + sizeof(suffix) > sizeof(uri)) {
                    fprintf(stderr,
                        "Could not build disallowed UTS #46 property U+%04X\n",
                        candidates[candidate]);
                    failures += 1u;
                    continue;
                }
                memcpy(uri + length, suffix, sizeof(suffix));
                parsed = try_make_uri(uri);
                disallowed_property_checked += 1u;
                if (parsed != NULL) {
                    if (failures < 20u) {
                        fprintf(stderr,
                            "disallowed UTS #46 scalar U+%04X was accepted\n",
                            candidates[candidate]);
                    }
                    failures += 1u;
                }
            }
            continue;
        }
        if (status == 2u && mapping_text == NULL) {
            fprintf(stderr, "Mapped IDNA property has no mapping: U+%04X\n",
                start);
            failures += 1u;
            break;
        }
        if (mapping_text != NULL) {
            while (*mapping_text == ' ' || *mapping_text == '\t')
                mapping_text += 1u;
            cursor = mapping_text + strlen(mapping_text);
            while (cursor > mapping_text &&
                    (cursor[-1] == ' ' || cursor[-1] == '\t')) *--cursor = '\0';
        }
        for (uint32_t scalar = start; scalar <= end; scalar += 1u) {
            char source_uri[192] = "https://";
            char expected_uri[192] = "https://";
            static const char suffix[] = "a.example/";
            size_t source_length = strlen(source_uri);
            size_t expected_length = strlen(expected_uri);
            int dns_label_safe = 1;
            struct cxcore_System_Uri *source;
            struct cxcore_System_Uri *expected;
            const struct cxcore_System_String *source_host;
            const struct cxcore_System_String *expected_host;
            if (!append_utf8_scalar(source_uri, sizeof(source_uri),
                    &source_length, scalar) ||
                (status == 2u && !append_idna_mapping_scalars(expected_uri,
                    sizeof(expected_uri), &expected_length, mapping_text,
                    &dns_label_safe)) ||
                source_length + sizeof(suffix) > sizeof(source_uri) ||
                expected_length + sizeof(suffix) > sizeof(expected_uri)) {
                fprintf(stderr, "Could not build UTS #46 property U+%04X\n",
                    scalar);
                failures += 1u;
                continue;
            }
            memcpy(source_uri + source_length, suffix, sizeof(suffix));
            memcpy(expected_uri + expected_length, suffix, sizeof(suffix));
            source = try_make_uri(source_uri);
            if (status == 2u && !dns_label_safe) {
                mapped_property_checked += 1u;
                mapped_disallowed_ascii_checked += 1u;
                if (source != NULL) {
                    if (failures < 20u) {
                        fprintf(stderr,
                            "UTS #46 mapping U+%04X to non-DNS ASCII was accepted\n",
                            scalar);
                    }
                    failures += 1u;
                }
                continue;
            }
            expected = try_make_uri(expected_uri);
            if (status == 2u) mapped_property_checked += 1u;
            else ignored_property_checked += 1u;
            if ((source == NULL) != (expected == NULL)) {
                if (failures < 20u) {
                    fprintf(stderr,
                        "UTS #46 %s mapping U+%04X disagreed on host validity "
                        "(source=%d expected=%d, [%s] vs [%s])\n",
                        status == 2u ? "mapped" : "ignored", scalar,
                        source != NULL, expected != NULL, source_uri,
                        expected_uri);
                }
                failures += 1u;
                continue;
            }
            if (source == NULL) continue;
            source_host = cxcore_System_Uri_Host___const_get(source);
            expected_host = cxcore_System_Uri_Host___const_get(expected);
            if (!string_values_equal(source_host, expected_host)) {
                if (failures < 20u) {
                    fprintf(stderr,
                        "UTS #46 %s mapping U+%04X produced a different host\n",
                        status == 2u ? "mapped" : "ignored", scalar);
                }
                failures += 1u;
            }
        }
    }
    fclose(mapping_table);
    mapping_table = NULL;
    if (mapped_property_checked != 6465u || ignored_property_checked != 294u ||
        mapped_disallowed_ascii_checked != 304u ||
        disallowed_property_checked != 1321u) {
        fprintf(stderr,
            "Expected 6465 mapped (304 non-DNS ASCII), 294 ignored, and 1321 "
            "disallowed UTS #46 properties, checked %zu, %zu, %zu, and %zu\n",
            mapped_property_checked, ignored_property_checked,
            mapped_disallowed_ascii_checked, disallowed_property_checked);
        failures += 1u;
    }
    printf("UTS #46 mapping properties: rejected %zu leading marks, "
        "accepted %zu ignored and %zu starter-mapped marks; checked %zu "
        "mapped and %zu ignored scalars (%zu non-DNS ASCII mappings rejected), "
        "plus %zu disallowed range endpoints, failures %zu\n",
        checked, ignored_checked, mapped_nonmark_checked,
        mapped_property_checked, ignored_property_checked,
        mapped_disallowed_ascii_checked, disallowed_property_checked,
        failures);

cleanup:
    if (unicode_data != NULL) fclose(unicode_data);
    if (mapping_table != NULL) fclose(mapping_table);
    free(marks);
    free(mapping_status);
    free(mapping_first);
    return failures == 0u ? 0 : 1;
}

static int run_idna_conformance(const char *path) {
    FILE *input = open_binary_file(path);
    char line[4096];
    int version_found = 0;
    size_t line_number = 0u;
    size_t checked = 0u;
    size_t rejected_checked = 0u;
    size_t failed = 0u;
    if (input == NULL) {
        fprintf(stderr, "Could not open UTS #46 data file: %s\n", path);
        return 1;
    }
    while (fgets(line, sizeof(line), input) != NULL) {
        char *columns[7];
        char *comment = strchr(line, '#');
        char *cursor = line;
        char source[2048];
        char expected[2048];
        char uri_text[4096];
        struct cxcore_System_Uri *uri;
        line_number += 1u;
        if (strstr(line, "# Version: 18.0.0") != NULL) version_found = 1;
        if (comment != NULL) *comment = '\0';
        if (strchr(line, ';') == NULL) continue;
        for (size_t index = 0u; index < 6u; index += 1u) {
            columns[index] = cursor;
            char *separator = strchr(cursor, ';');
            if (separator == NULL) {
                columns[index] = NULL;
                break;
            }
            *separator = '\0';
            cursor = separator + 1u;
        }
        columns[6] = cursor;
        if (columns[0] == NULL) continue;
        for (size_t index = 0u; index < 7u; index += 1u) {
            columns[index] = trim_idna_column(columns[index]);
        }
        const char *ascii_status = columns[4][0] != '\0'
            ? columns[4] : columns[2];
        int has_host_rule_error = idna_status_has_host_rule_error(ascii_status);
        int has_dns_length_error = idna_status_has_dns_length_error(ascii_status);
        if (!idna_status_is_clear(ascii_status) && !has_host_rule_error &&
            !(has_dns_length_error &&
                dns_ascii_has_length_error(columns[3]))) continue;
        const char *ascii_column = columns[3][0] != '\0'
            ? columns[3] : (columns[1][0] != '\0' ? columns[1] : columns[0]);
        if (!decode_idna_column(columns[0], source, sizeof(source)) ||
            !decode_idna_column(ascii_column, expected, sizeof(expected)) ||
            !is_dns_ascii(expected) || !is_uri_safe_dns_source(source) ||
            snprintf(uri_text, sizeof(uri_text), "https://%s/", source) >=
                (int)sizeof(uri_text)) continue;
        if (!idna_status_is_clear(ascii_status) &&
            (has_host_rule_error || dns_ascii_has_length_error(expected))) {
            rejected_checked += 1u;
            uri = try_make_uri(uri_text);
            if (uri != NULL) {
                if (failed < 20u) {
                    fprintf(stderr,
                        "UTS #46 invalid DNS vector accepted at line %zu: source [%s], status [%s], expected ASCII [%s]\n",
                        line_number, source, ascii_status, expected);
                }
                failed += 1u;
            }
            continue;
        }
        checked += 1u;
        uri = try_make_uri(uri_text);
        if (uri == NULL || !equals(cxcore_System_Uri_Host___const_get(uri),
                expected)) {
            if (failed < 20u) {
                fprintf(stderr, "UTS #46 mismatch at line %zu: source [%s], expected [%s]",
                    line_number, source, expected);
                if (uri != NULL) {
                    struct cxcore_System_String *actual =
                        cxcore_System_Uri_Host___const_get(uri);
                    fprintf(stderr, ", actual [%.*s]", (int)actual->_length,
                        (const char *)actual->_data);
                } else {
                    fprintf(stderr, ", URI was rejected: %s",
                        idna_last_uri_error);
                }
                fputc('\n', stderr);
            }
            failed += 1u;
        }
    }
    fclose(input);
    if (!version_found) {
        fprintf(stderr, "UTS #46 test data is not version 18.0.0\n");
        return 1;
    }
    printf("UTS #46 DNS host vectors: checked %zu accepted, %zu rejected, %zu failures\n",
        checked, rejected_checked, failed);
    if (checked != 558u) {
        fprintf(stderr, "Expected 558 accepted DNS-safe vectors, found %zu\n",
            checked);
        return 1;
    }
    if (rejected_checked == 0u) {
        fputs("Expected rejected DNS-safe UTS #46 vectors, found none\n",
            stderr);
        return 1;
    }
    if (rejected_checked != 5248u) {
        fprintf(stderr,
            "Expected 5248 rejected IDNA-rule DNS vectors, found %zu\n",
            rejected_checked);
        return 1;
    }
    return failed != 0u ? 1 : 0;
}

int main(int argc, char **argv) {
    struct cxcore_System_Uri *absolute;
    struct cxcore_System_Uri *opaque_mail;
    struct cxcore_System_Uri *opaque_urn;
    struct cxcore_System_Uri *ipv6;
    struct cxcore_System_Uri *mapped_ipv6;
    struct cxcore_System_Uri *idn_bucher;
    struct cxcore_System_Uri *idn_multilabel;
    struct cxcore_System_Uri *idn_rooted;
    struct cxcore_System_Uri *idn_mapped_nfc;
    struct cxcore_System_Uri *idn_contextj;
    struct cxcore_System_Uri *idn_contexto;
    struct cxcore_System_Uri *idn_ascii_alabel;
    struct cxcore_System_Uri *idn_fullwidth;
    struct cxcore_System_Uri *idn_mapped_separators;
    struct cxcore_System_Uri *idn_valid_symbol;
    struct cxcore_System_Uri *idn_valid_nonemoji_symbol;
    struct cxcore_System_Uri *idn_ignored;
    struct cxcore_System_Uri *idn_deviation;
    struct cxcore_System_Uri *idn_greek_final_sigma;
    struct cxcore_System_Uri *idn_greek_mapped_sigma;
    struct cxcore_System_Uri *idn_greek_alabel;
    struct cxcore_System_Uri *escaped_idn_host;
    struct cxcore_System_Uri *escaped_ascii_host;
    struct cxcore_System_Uri *escaped_reserved_host;
    struct cxcore_System_Uri *ascii_reg_name;
    struct cxcore_System_Uri *subdelim_reg_name;
    struct cxcore_System_Uri *ipv6_zone;
    struct cxcore_System_Uri *repeated_slashes;
    struct cxcore_System_Uri *base;
    struct cxcore_System_Uri *resolved;
    struct cxcore_System_Uri *query;
    struct cxcore_System_Uri *fragment;
    struct cxcore_System_Uri *rest_fragment_base;
    struct cxcore_System_Uri *rest_fragment_target;
    struct cxcore_System_String *escaped;
    struct cxcore_System_String *uri_escaped;
    struct cxcore_System_String *unescaped;
    struct cxcore_System_Uri *supplementary_label;
    struct cxcore_System_Uri *supplementary_max_host;
    cx_char supplementary_label_input[80];
    cx_char supplementary_name_input[240];
    cx_uint supplementary_input_length;

    cx_gc_check_thread();
    if (argc == 2) return run_idna_conformance(argv[1]);
    if (argc == 4 && strcmp(argv[1], "--idna-leading-mark-properties") == 0)
        return run_idna_leading_mark_properties(argv[2], argv[3]);
    assert(argc == 1);
    absolute = make_uri("HTTPS://Example.COM:443/a/../b c?q=hello world#top");
    assert(cxcore_System_Uri_IsAbsoluteUri___const_get(absolute));
    assert(equals(cxcore_System_Uri_Scheme___const_get(absolute), "https"));
    assert(equals(cxcore_System_Uri_Host___const_get(absolute), "example.com"));
    assert(cxcore_System_Uri_Port___const_get(absolute) == 443);
    assert(cxcore_System_Uri_IsDefaultPort___const_get(absolute));
    assert(equals(cxcore_System_Uri_AbsolutePath___const_get(absolute), "/b%20c"));
    assert(equals(cxcore_System_Uri_Query___const_get(absolute), "?q=hello%20world"));
    assert(equals(cxcore_System_Uri_Fragment___const_get(absolute), "#top"));
    assert(equals(cxcore_System_Uri_ToString(absolute),
        "https://example.com/b%20c?q=hello%20world#top"));
    assert(!cxcore_System_Uri_IsOpaqueUri___const_get(absolute));

    opaque_mail = make_uri("MAILTO:User@example.com?subject=hello world#message");
    assert(cxcore_System_Uri_IsAbsoluteUri___const_get(opaque_mail));
    assert(cxcore_System_Uri_IsOpaqueUri___const_get(opaque_mail));
    assert(equals(cxcore_System_Uri_Scheme___const_get(opaque_mail), "mailto"));
    assert(equals(cxcore_System_Uri_OpaquePart___const_get(opaque_mail),
        "User@example.com"));
    assert(equals(cxcore_System_Uri_Query___const_get(opaque_mail),
        "?subject=hello%20world"));
    assert(equals(cxcore_System_Uri_Fragment___const_get(opaque_mail), "#message"));
    assert(equals(cxcore_System_Uri_AbsoluteUri___const_get(opaque_mail),
        "mailto:User@example.com?subject=hello%20world#message"));

    opaque_urn = make_uri("URN:isbn:0451450523");
    assert(cxcore_System_Uri_IsOpaqueUri___const_get(opaque_urn));
    assert(equals(cxcore_System_Uri_ToString(opaque_urn), "urn:isbn:0451450523"));

    ipv6 = make_uri("http://[2001:DB8::1]:8080/path");
    assert(equals(cxcore_System_Uri_Host___const_get(ipv6), "[2001:db8::1]"));
    assert(cxcore_System_Uri_Port___const_get(ipv6) == 8080);
    assert(equals(cxcore_System_Uri_ToString(ipv6),
        "http://[2001:db8::1]:8080/path"));
    mapped_ipv6 = make_uri("http://[::ffff:192.0.2.1]/");
    assert(equals(cxcore_System_Uri_ToString(mapped_ipv6),
        "http://[::ffff:192.0.2.1]/"));
    ipv6_zone = make_uri("http://[FE80::1%25En0]/");
    assert(equals(cxcore_System_Uri_Host___const_get(ipv6_zone),
        "[fe80::1%25En0]"));
    assert(equals(cxcore_System_Uri_ToString(ipv6_zone),
        "http://[fe80::1%25En0]/"));

    escaped_idn_host = make_uri("https://b%C3%BCcher.example/path");
    assert(equals(cxcore_System_Uri_Host___const_get(escaped_idn_host),
        "xn--bcher-kva.example"));
    assert(equals(cxcore_System_Uri_ToString(escaped_idn_host),
        "https://xn--bcher-kva.example/path"));
    escaped_ascii_host = make_uri("https://%65XAMPLE.com/path");
    assert(equals(cxcore_System_Uri_Host___const_get(escaped_ascii_host),
        "example.com"));
    escaped_reserved_host = make_uri("http://Ex%2fample.com/path");
    assert(equals(cxcore_System_Uri_Host___const_get(escaped_reserved_host),
        "ex%2Fample.com"));
    ascii_reg_name = make_uri("http://_Service._TCP.Example/path");
    assert(equals(cxcore_System_Uri_Host___const_get(ascii_reg_name),
        "_service._tcp.example"));
    assert(equals(cxcore_System_Uri_ToString(ascii_reg_name),
        "http://_service._tcp.example/path"));
    subdelim_reg_name = make_uri("http://Host!$&'()*+,;=.example/path");
    assert(equals(cxcore_System_Uri_Host___const_get(subdelim_reg_name),
        "host!$&'()*+,;=.example"));
    assert(equals(cxcore_System_Uri_ToString(subdelim_reg_name),
        "http://host!$&'()*+,;=.example/path"));
    assert_uri_rejected("https://%C3%28.example/");

    idn_bucher = make_uri("https://bücher.example/path");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_bucher),
        "xn--bcher-kva.example"));
    assert(equals(cxcore_System_Uri_ToString(idn_bucher),
        "https://xn--bcher-kva.example/path"));
    idn_multilabel = make_uri("https://例え.テスト/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_multilabel),
        "xn--r8jz45g.xn--zckzah"));
    idn_rooted = make_uri("https://bücher.example./");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_rooted),
        "xn--bcher-kva.example."));
    idn_mapped_nfc = make_uri("https://BÜCHER.example/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_mapped_nfc),
        "xn--bcher-kva.example"));
    idn_contextj = make_uri("https://क्‌ष.example/");
    assert(cxcore_System_Uri_Host___const_get(idn_contextj)->_length > 0u);
    idn_contexto = make_uri("https://l·l.example/");
    assert(cxcore_System_Uri_Host___const_get(idn_contexto)->_length > 0u);
    idn_ascii_alabel = make_uri("https://XN--BCHER-KVA.example/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_ascii_alabel),
        "xn--bcher-kva.example"));
    idn_fullwidth = make_uri("https://ＦＯＯ．例え/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_fullwidth),
        "foo.xn--r8jz45g"));
    // Unicode 18.0.0 UTS #46 IdnaTestV2.txt lines 306-315 combine
    // ideographic-dot mapping with fullwidth uppercase ASCII mapping.
    idn_mapped_separators = make_uri("https://日本語。ＪＰ/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_mapped_separators),
        "xn--wgv71a119e.jp"));
    // Unicode 18.0.0 UTS #46 IdnaTestV2.txt line 316 covers a valid
    // non-letter code point in a DNS label.
    idn_valid_symbol = make_uri("https://☕/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_valid_symbol),
        "xn--53h"));
    // Unicode 18.0.0 UTS #46 IdnaTestV2.txt lines 193-196 include a
    // valid symbol from a different Unicode block.
    idn_valid_nonemoji_symbol = make_uri("https://᧚/");
    assert(equals(cxcore_System_Uri_Host___const_get(
        idn_valid_nonemoji_symbol), "xn--pkf"));
    idn_ignored = make_uri("https://ex­ample.example/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_ignored),
        "example.example"));
    idn_deviation = make_uri("https://faß.example/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_deviation),
        "xn--fa-hia.example"));

    // Unicode 18.0.0 UTS #46 IdnaTestV2.txt lines 224-235 cover the
    // non-transitional distinction between final sigma and ordinary sigma.
    idn_greek_final_sigma = make_uri("https://βόλος.com/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_greek_final_sigma),
        "xn--nxasmm1c.com"));
    idn_greek_mapped_sigma = make_uri("https://ΒΌΛΟΣ.COM/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_greek_mapped_sigma),
        "xn--nxasmq6b.com"));
    idn_greek_alabel = make_uri("https://XN--NXASMM1C.COM/");
    assert(equals(cxcore_System_Uri_Host___const_get(idn_greek_alabel),
        "xn--nxasmm1c.com"));

    supplementary_input_length = 0u;
    supplementary_label_input[supplementary_input_length++] = 'h';
    supplementary_label_input[supplementary_input_length++] = 't';
    supplementary_label_input[supplementary_input_length++] = 't';
    supplementary_label_input[supplementary_input_length++] = 'p';
    supplementary_label_input[supplementary_input_length++] = ':';
    supplementary_label_input[supplementary_input_length++] = '/';
    supplementary_label_input[supplementary_input_length++] = '/';
    supplementary_input_length = append_repeated_scalar(
        supplementary_label_input, supplementary_input_length, 0x20000, 56u);
    supplementary_label_input[supplementary_input_length++] = '/';
    supplementary_label = make_uri_from_chars(supplementary_label_input,
        supplementary_input_length);
    assert(cxcore_System_Uri_Host___const_get(supplementary_label)->_length == 63u);
    assert(memcmp(cxcore_System_Uri_Host___const_get(supplementary_label)->_data,
        "xn--j50i", 8u) == 0);

    supplementary_input_length = 0u;
    supplementary_label_input[supplementary_input_length++] = 'h';
    supplementary_label_input[supplementary_input_length++] = 't';
    supplementary_label_input[supplementary_input_length++] = 't';
    supplementary_label_input[supplementary_input_length++] = 'p';
    supplementary_label_input[supplementary_input_length++] = ':';
    supplementary_label_input[supplementary_input_length++] = '/';
    supplementary_label_input[supplementary_input_length++] = '/';
    supplementary_input_length = append_repeated_scalar(
        supplementary_label_input, supplementary_input_length, 0x20000, 57u);
    supplementary_label_input[supplementary_input_length++] = '/';
    assert_uri_chars_rejected(supplementary_label_input,
        supplementary_input_length);

    supplementary_input_length = 0u;
    supplementary_name_input[supplementary_input_length++] = 'h';
    supplementary_name_input[supplementary_input_length++] = 't';
    supplementary_name_input[supplementary_input_length++] = 't';
    supplementary_name_input[supplementary_input_length++] = 'p';
    supplementary_name_input[supplementary_input_length++] = ':';
    supplementary_name_input[supplementary_input_length++] = '/';
    supplementary_name_input[supplementary_input_length++] = '/';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 56u);
    supplementary_name_input[supplementary_input_length++] = '.';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 56u);
    supplementary_name_input[supplementary_input_length++] = '.';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 56u);
    supplementary_name_input[supplementary_input_length++] = '.';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 54u);
    supplementary_name_input[supplementary_input_length++] = '/';
    supplementary_max_host = make_uri_from_chars(supplementary_name_input,
        supplementary_input_length);
    assert(cxcore_System_Uri_Host___const_get(supplementary_max_host)->_length ==
        253u);

    supplementary_name_input[supplementary_input_length - 1u] = '.';
    supplementary_name_input[supplementary_input_length++] = '/';
    supplementary_max_host = make_uri_from_chars(supplementary_name_input,
        supplementary_input_length);
    assert(cxcore_System_Uri_Host___const_get(supplementary_max_host)->_length ==
        254u);

    supplementary_input_length = 0u;
    supplementary_name_input[supplementary_input_length++] = 'h';
    supplementary_name_input[supplementary_input_length++] = 't';
    supplementary_name_input[supplementary_input_length++] = 't';
    supplementary_name_input[supplementary_input_length++] = 'p';
    supplementary_name_input[supplementary_input_length++] = ':';
    supplementary_name_input[supplementary_input_length++] = '/';
    supplementary_name_input[supplementary_input_length++] = '/';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 56u);
    supplementary_name_input[supplementary_input_length++] = '.';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 56u);
    supplementary_name_input[supplementary_input_length++] = '.';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 56u);
    supplementary_name_input[supplementary_input_length++] = '.';
    supplementary_input_length = append_repeated_scalar(
        supplementary_name_input, supplementary_input_length, 0x20000, 55u);
    supplementary_name_input[supplementary_input_length++] = '/';
    assert_uri_chars_rejected(supplementary_name_input,
        supplementary_input_length);

    assert_uri_rejected("https://a‌b.example/");
    assert_uri_rejected("https://a·b.example/");
    assert_uri_rejected("https://a・b.example/");
    assert_uri_rejected("https://α͵a.example/");
    assert_uri_rejected("https://àא.example/");
    assert_uri_rejected("https://א0٠.example/");
    // U+11C3A is General_Category=Mn with canonical combining class zero.
    assert_uri_rejected("https://𑰺/");
    assert_uri_rejected("https://ا1١.example/");
    assert_uri_rejected("https://bücher.ab--cd.example/");
    assert_uri_rejected("https://XN--.example/");
    assert_uri_rejected("https://xn--a.example/");
    assert_uri_rejected("https://xn--a_b.example/");
    assert_uri_rejected("https://xn--abc-.example/");
    assert_uri_rejected("https://xn--ib9b.example/");
    assert_uri_rejected("https://xn--dn32g.example/");
    assert_uri_rejected("https://xn--zzzzzzzzzzzzzzzzzzzz.example/");
    // IdnaTestV2.txt lines 289-294 mark U+2488 DIGIT ONE FULL STOP as V7.
    assert_uri_rejected("https://a⒈com/");

    repeated_slashes = make_uri("http://example.com/a//b//");
    assert(equals(cxcore_System_Uri_ToString(repeated_slashes),
        "http://example.com/a//b//"));

    fragment = make_uri("https://example.com/path#section?not-query");
    assert(equals(cxcore_System_Uri_Query___const_get(fragment), ""));
    assert(equals(cxcore_System_Uri_Fragment___const_get(fragment),
        "#section?not-query"));

    rest_fragment_base = make_uri("https://example.test/");
    rest_fragment_target = (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
        cxcore_System_Uri___typeinfo.Size);
    cxcore_System_Uri___constructor__2(rest_fragment_target, rest_fragment_base,
        make_string("wire/fragment?q=x%20%26%20y#route-fragment"));
    assert(equals(cxcore_System_Uri_ToString(rest_fragment_target),
        "https://example.test/wire/fragment?q=x%20%26%20y#route-fragment"));

    base = make_uri("https://example.com/a/b?old=1#old-fragment");
    resolved = (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
        cxcore_System_Uri___typeinfo.Size);
    cxcore_System_Uri___constructor__2(resolved, base,
        make_string("../c d?new=2#section"));
    assert(equals(cxcore_System_Uri_ToString(resolved),
        "https://example.com/c%20d?new=2#section"));

    query = (struct cxcore_System_Uri *)cxcore_System_Memory_Alloc(
        cxcore_System_Uri___typeinfo.Size);
    cxcore_System_Uri___constructor__2(query, base, make_string("?page=2"));
    assert(equals(cxcore_System_Uri_ToString(query),
        "https://example.com/a/b?page=2"));

    /* RFC 3986 section 5.4 normal and abnormal reference examples. */
    assert_resolves("g:h", "g:h");
    assert_resolves("g", "http://a/b/c/g");
    assert_resolves("./g", "http://a/b/c/g");
    assert_resolves("g/", "http://a/b/c/g/");
    assert_resolves("/g", "http://a/g");
    assert_resolves("//g", "http://g/");
    assert_resolves("?y", "http://a/b/c/d;p?y");
    assert_resolves("g?y", "http://a/b/c/g?y");
    assert_resolves("#s", "http://a/b/c/d;p?q#s");
    assert_resolves("g#s", "http://a/b/c/g#s");
    assert_resolves("g?y#s", "http://a/b/c/g?y#s");
    assert_resolves(";x", "http://a/b/c/;x");
    assert_resolves("g;x", "http://a/b/c/g;x");
    assert_resolves("g;x?y#s", "http://a/b/c/g;x?y#s");
    assert_resolves("", "http://a/b/c/d;p?q");
    assert_resolves(".", "http://a/b/c/");
    assert_resolves("./", "http://a/b/c/");
    assert_resolves("..", "http://a/b/");
    assert_resolves("../", "http://a/b/");
    assert_resolves("../g", "http://a/b/g");
    assert_resolves("../..", "http://a/");
    assert_resolves("../../", "http://a/");
    assert_resolves("../../g", "http://a/g");
    assert_resolves("../../../g", "http://a/g");
    assert_resolves("../../../../g", "http://a/g");
    assert_resolves("/./g", "http://a/g");
    assert_resolves("/../g", "http://a/g");
    assert_resolves("g.", "http://a/b/c/g.");
    assert_resolves(".g", "http://a/b/c/.g");
    assert_resolves("g..", "http://a/b/c/g..");
    assert_resolves("..g", "http://a/b/c/..g");
    assert_resolves("./../g", "http://a/b/g");
    assert_resolves("./g/.", "http://a/b/c/g/");
    assert_resolves("g/./h", "http://a/b/c/g/h");
    assert_resolves("g/../h", "http://a/b/c/h");
    assert_resolves("g;x=1/./y", "http://a/b/c/g;x=1/y");
    assert_resolves("g;x=1/../y", "http://a/b/c/y");
    assert_resolves("g?y/./x", "http://a/b/c/g?y/./x");
    assert_resolves("g#s/../x", "http://a/b/c/g#s/../x");
    assert_resolves("http:g", "http:g");

    escaped = cxcore_System_Uri_EscapeDataString(make_string("a b/é"));
    assert(equals(escaped, "a%20b%2F%C3%A9"));
    uri_escaped = cxcore_System_Uri_EscapeUriString(
        make_string("https://example.com/a b?q=x#part"));
    assert(equals(uri_escaped,
        "https://example.com/a%20b?q=x#part"));
    unescaped = cxcore_System_Uri_UnescapeDataString(escaped);
    assert(equals(unescaped, "a b/é"));
    return 0;
}
