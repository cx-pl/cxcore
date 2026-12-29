#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "../../../src/cxcore.h"
#include "../cxarena.h"
#include "../cxgc.h"
#include "Utf8.h"
#include "Text.internal.h"

CX_STRING_DEF(_empty, "");

static cx_bool cx_string_content_equals(
    const struct cxcore_System_String *left,
    const struct cxcore_System_String *right) {
    if (left == right) {
        return 1;
    }
    if (left == CX_NULL || right == CX_NULL || left->_length != right->_length) {
        return 0;
    }
    return left->_length == 0 ||
        (left->_data != CX_NULL && right->_data != CX_NULL &&
         memcmp(left->_data, right->_data, left->_length) == 0);
}

static cx_int cx_string_content_compare(
    const struct cxcore_System_String *left,
    const struct cxcore_System_String *right) {
    cx_uint commonLength;
    int byteComparison;

    if (left == right) {
        return 0;
    }
    if (left == CX_NULL) {
        return -1;
    }
    if (right == CX_NULL) {
        return 1;
    }

    commonLength = left->_length < right->_length
        ? left->_length
        : right->_length;
    if (commonLength > 0 && left->_data != CX_NULL && right->_data != CX_NULL) {
        byteComparison = memcmp(left->_data, right->_data, commonLength);
        if (byteComparison < 0) {
            return -1;
        }
        if (byteComparison > 0) {
            return 1;
        }
    }
    if (left->_length < right->_length) {
        return -1;
    }
    if (left->_length > right->_length) {
        return 1;
    }
    return 0;
}

struct cxcore_System_String *cxcore_System_String_ToString(const struct cxcore_System_String * __this) {
    return (struct cxcore_System_String *)__this;
}

cx_bool cxcore_System_String_Equals(
    const struct cxcore_System_String * __this,
    struct cxcore_System_Nullable nullableOther) {
    struct cxcore_System_Object *other =
        (struct cxcore_System_Object *)cx_nullable_get_reference(&nullableOther);
    if (other == CX_NULL ||
        CX_GET_TYPEINFO(other).Hash != 0x39E2CB3A11136EA4ULL) {
        return 0;
    }
    return cx_string_content_equals(
        __this, (const struct cxcore_System_String *)other);
}

cx_int cxcore_System_String_GetHashCode(
    const struct cxcore_System_String * __this) {
    cx_uint hash = 2166136261u;
    cx_uint index;
    const cx_byte *bytes = (const cx_byte *)__this->_data;
    for (index = 0; index < __this->_length; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return (cx_int)hash;
}

struct cxcore_System_String *cxcore_System_String___cx_operator_plus(
    const struct cxcore_System_String *left,
    const struct cxcore_System_String *right) {
    cx_uint leftLength = left == CX_NULL ? 0 : left->_length;
    cx_uint rightLength = right == CX_NULL ? 0 : right->_length;
    cx_uint length;
    cx_byte *data;
    struct cxcore_System_String *result;

    if (leftLength > UINT_MAX - rightLength ||
        (leftLength != 0 && left->_data == CX_NULL) ||
        (rightLength != 0 && right->_data == CX_NULL)) {
        abort();
    }
    length = leftLength + rightLength;
    data = length == 0
        ? CX_NULL
        : (cx_byte *)cxcore_System_Memory_Alloc(length);
    if (leftLength != 0) {
        memcpy(data, left->_data, leftLength);
    }
    if (rightLength != 0) {
        memcpy(data + leftLength, right->_data, rightLength);
    }
    result = (struct cxcore_System_String *)cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    cxcore_System_String___constructor__2(result, length, data);
    return result;
}

cx_bool cxcore_System_String___cx_operator_equal(
    const struct cxcore_System_String * __this,
    const struct cxcore_System_String *other) {
    return cx_string_content_equals(__this, other);
}

cx_bool cxcore_System_String___cx_operator_not_equal(
    const struct cxcore_System_String * __this,
    const struct cxcore_System_String *other) {
    return !cx_string_content_equals(__this, other);
}

cx_bool cxcore_System_String___cx_operator_less(
    const struct cxcore_System_String * __this,
    const struct cxcore_System_String *other) {
    return cx_string_content_compare(__this, other) < 0;
}

cx_bool cxcore_System_String___cx_operator_less_equal(
    const struct cxcore_System_String * __this,
    const struct cxcore_System_String *other) {
    return cx_string_content_compare(__this, other) <= 0;
}

cx_bool cxcore_System_String___cx_operator_greater(
    const struct cxcore_System_String * __this,
    const struct cxcore_System_String *other) {
    return cx_string_content_compare(__this, other) > 0;
}

cx_bool cxcore_System_String___cx_operator_greater_equal(
    const struct cxcore_System_String * __this,
    const struct cxcore_System_String *other) {
    return cx_string_content_compare(__this, other) >= 0;
}

const struct cxcore_System_String *
    cxcore_System_String_Empty___const_get() {
    return &_empty;
}

cx_uint cxcore_System_String_Length___const_get(const struct cxcore_System_String * __this) {
    const cx_byte *bytes;
    size_t offset = 0;
    cx_uint count = 0;

    if (__this == NULL || __this->_data == NULL) {
        return 0;
    }

    bytes = (const cx_byte *)__this->_data;
    while (offset < __this->_length) {
        cx_uint scalar;
        size_t byteCount;
        if (cx_utf8_decode(bytes + offset, __this->_length - offset, &scalar, &byteCount)) {
            offset += byteCount;
        } else {
            /* Invalid input bytes each count as one replacement character. */
            ++offset;
        }
        ++count;
    }
    return count;
}

cx_char cxcore_System_String_Item___const_get(const struct cxcore_System_String * __this, cx_uint index) {
    const cx_byte *bytes;
    size_t offset = 0;
    cx_uint current = 0;

    if (__this == NULL || (__this->_length != 0 && __this->_data == NULL)) {
        return -1;
    }

    bytes = (const cx_byte *)__this->_data;
    while (offset < __this->_length) {
        cx_uint scalar;
        size_t byteCount;
        if (!cx_utf8_decode(bytes + offset, __this->_length - offset, &scalar, &byteCount)) {
            if (current == index) {
                return -1;
            }
            ++offset;
        } else {
            if (current == index) {
                return (cx_char)scalar;
            }
            offset += byteCount;
        }
        ++current;
    }
    return -1;
}

void cxcore_System_String___constructor(struct cxcore_System_String * __this) {
    cxcore_System_Object___constructor(&__this->__base);
    CX_INIT_VTABLE(__this, cxcore_System_String);
    __this->_length = 0;
    cx_gc_store_reference((cx_ptr *)&__this->_data, CX_NULL);
}

CX_EXPORT void cxcore_System_String___constructor__2(struct cxcore_System_String * __this, cx_uint length,
                           cx_ptr data) {
    cxcore_System_Object___constructor(&__this->__base);
    CX_INIT_VTABLE(__this, cxcore_System_String);
    __this->_length = length;
    cx_gc_store_reference(
        (cx_ptr *)&__this->_data, length == 0 ? CX_NULL : data);
}

void cxcore_System_String___constructor__3(struct cxcore_System_String * __this, cx_uint length, cx_char ch) {
    cx_byte encoded[4];
    size_t encodedLength = cx_utf8_encode((cx_uint)ch, encoded);
    size_t byteLength;
    cx_byte *data;
    cx_uint index;

    if (length != 0 && (encodedLength == 0 || (size_t)length > (size_t)UINT_MAX / encodedLength)) {
        abort();
    }
    byteLength = length == 0 ? 0 : (size_t)length * encodedLength;
    cxcore_System_String___constructor(__this);
    data = byteLength == 0 ? NULL
                           : (cx_byte *)cx_gc_alloc_for_owner(
                                 __this, byteLength,
                                 cx_arena_maximum_alignment());
    for (index = 0; index < length; ++index) {
        memcpy(data + ((size_t)index * encodedLength), encoded, encodedLength);
    }

    __this->_length = (cx_uint)byteLength;
    cx_gc_store_reference((cx_ptr *)&__this->_data, data);
}

typedef struct cxcore_System_WideString cx_wide_string;

cx_wide_string *cxcore_System_String_ToWideString(
    const struct cxcore_System_String *self) {
    const cx_byte *bytes = self->_data;
    size_t offset = 0, count;
    cx_uint scalar, length = 0, index = 0;
    cx_wchar *data;
    cx_wide_string *result;
    cx_gc_check_thread();
    while (offset < self->_length) {
        if (!cx_utf8_decode(bytes + offset, self->_length - offset, &scalar, &count)) cx_encoding_error((cx_uint)offset);
        if (length > UINT_MAX / sizeof(cx_wchar) - 2) cx_text_overflow();
        length += scalar > 0xFFFF ? 2 : 1;
        offset += count;
    }
    data = length == 0 ? NULL : cxcore_System_Memory_Alloc(length * (cx_uint)sizeof(cx_wchar));
    offset = 0;
    while (offset < self->_length) {
        if (!cx_utf8_decode(bytes + offset, self->_length - offset, &scalar, &count)) cx_encoding_error((cx_uint)offset);
        if (scalar <= 0xFFFF) data[index++] = (cx_wchar)scalar;
        else { scalar -= 0x10000; data[index++] = (cx_wchar)(0xD800 + (scalar >> 10)); data[index++] = (cx_wchar)(0xDC00 + (scalar & 0x3FF)); }
        offset += count;
    }
    result = cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    cxcore_System_WideString___constructor(result);
    cx_gc_store_reference(&result->_data, data);
    result->_length = length;
    return result;
}
