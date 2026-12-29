#include "cxcore.h"
#include "../Text.internal.h"
#include "../../cxio.internal.h"
#include "../../../platform.h"
#include "../../../../include/cxruntime.h"
#include "../Utf8.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct cxcore_System_String cx_string;

#if !defined(CX_USE_GENERATED_CORE)
extern void __cx_io_init_CXCORE(void);
#define CX_PATH_METADATA_INIT() __cx_io_init_CXCORE()
#else
#define CX_PATH_METADATA_INIT() ((void)0)
#endif

CX_STRING_DEF(cx_path_invalid, "Path values cannot contain embedded NUL characters.");
CX_STRING_DEF(cx_path_empty, "The path cannot be empty.");
CX_STRING_DEF(cx_path_parameter, "path");
CX_STRING_DEF(cx_path_error_message, "The path operation failed.");
CX_STRING_DEF(cx_path_operation_full_path, "GetFullPath");
CX_STRING_DEF(cx_path_operation_temp_path, "GetTempPath");
CX_STRING_DEF(cx_path_operation_temp_file, "GetTempFileName");
CX_STRING_DEF(cx_path_error_domain_win32, "win32");
CX_STRING_DEF(cx_path_error_domain_errno, "errno");

static CX_NORETURN void cx_path_invalid_value(void) {
    struct cxcore_System_ArgumentException *error =
        cx_exception_allocate_durable(cxcore_System_ArgumentException___typeinfo.Size);
    cxcore_System_ArgumentException___constructor__3(
        error, cx_nullable_wrap_payload((cx_ptr)&cx_path_invalid),
        cx_nullable_wrap_payload((cx_ptr)&cx_path_parameter));
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static CX_NORETURN void cx_path_empty_value(void) {
    struct cxcore_System_ArgumentException *error =
        cx_exception_allocate_durable(cxcore_System_ArgumentException___typeinfo.Size);
    cxcore_System_ArgumentException___constructor__3(
        error, cx_nullable_wrap_payload((cx_ptr)&cx_path_empty),
        cx_nullable_wrap_payload((cx_ptr)&cx_path_parameter));
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static int cx_path_is_separator(cx_byte value) {
#if defined(CX_PLATFORM_WIN)
    return value == '/' || value == '\\';
#else
    return value == '/';
#endif
}

static int cx_path_is_rooted_bytes(const cx_byte *bytes, cx_uint length) {
    if (length == 0) return 0;
#if defined(CX_PLATFORM_WIN)
    return cx_path_is_separator(bytes[0]) ||
        (length >= 2 && ((bytes[0] >= 'A' && bytes[0] <= 'Z') ||
                         (bytes[0] >= 'a' && bytes[0] <= 'z')) &&
         bytes[1] == ':');
#else
    return bytes[0] == '/';
#endif
}

static int cx_path_is_fully_qualified_bytes(const cx_byte *bytes, cx_uint length) {
#if defined(CX_PLATFORM_WIN)
    if (length >= 3 &&
        ((bytes[0] >= 'A' && bytes[0] <= 'Z') ||
         (bytes[0] >= 'a' && bytes[0] <= 'z')) &&
        bytes[1] == ':' && cx_path_is_separator(bytes[2])) return 1;
    return length >= 2 && cx_path_is_separator(bytes[0]) &&
        cx_path_is_separator(bytes[1]);
#else
    return length != 0 && bytes[0] == '/';
#endif
}

static cx_string *cx_path_substring(
    const cx_string *path, cx_uint start, cx_uint length) {
    cx_string *result;
    cx_byte *data;
    if (length == 0) return (cx_string *)cxcore_System_String_Empty___const_get();
    data = (cx_byte *)cxcore_System_Memory_Alloc(length);
    memcpy(data, (const cx_byte *)path->_data + start, length);
    result = (cx_string *)cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    cxcore_System_String___constructor__2(result, length, data);
    return result;
}

static cx_string *cx_path_concat(
    const cx_string *left, const cx_string *right, int insertSeparator) {
    cx_uint leftLength = left == CX_NULL ? 0 : left->_length;
    cx_uint rightLength = right == CX_NULL ? 0 : right->_length;
    cx_uint separatorLength = insertSeparator ? 1u : 0u;
    cx_uint length;
    cx_byte *data;
    cx_string *result;
    if (leftLength > UINT_MAX - rightLength ||
        leftLength + rightLength > UINT_MAX - separatorLength) {
        cx_text_overflow();
    }
    length = leftLength + rightLength + separatorLength;
    if (length == 0) return (cx_string *)cxcore_System_String_Empty___const_get();
    data = (cx_byte *)cxcore_System_Memory_Alloc(length);
    if (leftLength != 0) memcpy(data, left->_data, leftLength);
    if (insertSeparator) {
#if defined(CX_PLATFORM_WIN)
        data[leftLength] = '\\';
#else
        data[leftLength] = '/';
#endif
    }
    if (rightLength != 0)
        memcpy(data + leftLength + separatorLength, right->_data, rightLength);
    result = (cx_string *)cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    cxcore_System_String___constructor__2(result, length, data);
    return result;
}

static void cx_path_require(const cx_string *path, const char *parameter) {
    if (path == CX_NULL) cx_text_argument_null(parameter);
    if (path->_length != 0 && path->_data == CX_NULL) cx_text_argument_range(parameter);
    if (path->_length != 0 && memchr(path->_data, 0, path->_length) != NULL)
        cx_path_invalid_value();
}

static void cx_path_validate_optional(const cx_string *path) {
    if (path != CX_NULL && path->_length != 0 && path->_data == CX_NULL)
        cx_text_argument_range("path");
    if (path != CX_NULL && path->_length != 0 &&
        memchr(path->_data, 0, path->_length) != NULL)
        cx_path_invalid_value();
}

typedef struct cx_path_native_call {
    void *path;
    size_t pathLength;
    void *basePath;
    size_t basePathLength;
    void *result;
    size_t resultLength;
    int nativeErrorCode;
    int operation;
    int succeeded;
} cx_path_native_call;

enum {
    CX_PATH_CALL_FULL_PATH,
    CX_PATH_CALL_TEMP_PATH,
    CX_PATH_CALL_TEMP_FILE
};

static void *cx_path_copy_native(const cx_string *path, size_t *length) {
#if defined(CX_PLATFORM_WIN)
    struct cxcore_System_WideString *wide =
        cxcore_System_String_ToWideString(path);
    cx_wchar *copy;
    *length = (size_t)wide->_length;
    if (*length > SIZE_MAX / sizeof(cx_wchar) - 1u) cx_text_overflow();
    copy = (cx_wchar *)malloc((*length + 1u) * sizeof(cx_wchar));
    if (copy == NULL) cx_text_overflow();
    if (*length != 0) memcpy(copy, wide->_data, *length * sizeof(cx_wchar));
    copy[*length] = 0;
    return copy;
#else
    cx_byte *copy;
    *length = (size_t)path->_length;
    if (*length == SIZE_MAX) cx_text_overflow();
    copy = (cx_byte *)malloc(*length + 1u);
    if (copy == NULL) cx_text_overflow();
    if (*length != 0) memcpy(copy, path->_data, *length);
    copy[*length] = 0;
    return copy;
#endif
}

static void cx_path_native_call_run(void *state) {
    cx_path_native_call *call = (cx_path_native_call *)state;
    switch (call->operation) {
    case CX_PATH_CALL_FULL_PATH:
        call->succeeded = cx_platform_io_full_path(call->path, call->pathLength,
            call->basePath, call->basePathLength, &call->result,
            &call->resultLength, &call->nativeErrorCode);
        break;
    case CX_PATH_CALL_TEMP_PATH:
        call->succeeded = cx_platform_io_temp_path(&call->result,
            &call->resultLength, &call->nativeErrorCode);
        break;
    default:
        call->succeeded = cx_platform_io_temp_file(&call->result,
            &call->resultLength, &call->nativeErrorCode);
        break;
    }
}

static CX_NORETURN void cx_path_throw_native_error(
    const cx_string *path, const struct cxcore_System_String *operation,
    int nativeErrorCode) {
    struct cxcore_System_IO_IOException *error =
        cx_exception_allocate_durable(cxcore_System_IO_IOException___typeinfo.Size);
#if defined(CX_PLATFORM_WIN)
    const struct cxcore_System_String *domain = &cx_path_error_domain_win32;
#else
    const struct cxcore_System_String *domain = &cx_path_error_domain_errno;
#endif
    cx_string *durablePath = path == CX_NULL ? CX_NULL
        : (cx_string *)cx_exception_copy_durable((cx_ptr)path);
    cxcore_System_IO_IOException___constructor__5(error,
        cx_nullable_wrap_payload((cx_ptr)&cx_path_error_message),
        cx_nullable_wrap_payload((cx_ptr)operation),
        cx_nullable_wrap_payload((cx_ptr)durablePath),
        cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
    cx_exception_throw((cx_ptr)error, __FILE__, __LINE__);
}

static cx_string *cx_path_from_native(void *value, size_t length) {
#if defined(CX_PLATFORM_WIN)
    struct cxcore_System_WideString *wide;
    cx_string *result;
    if (length > UINT_MAX) {
        free(value);
        cx_text_overflow();
    }
    wide = cxcore_System_Memory_Alloc((cx_uint)sizeof(*wide));
    cxcore_System_WideString___constructor__2(wide, value, (cx_uint)length);
    result = cxcore_System_WideString_ToString(wide);
    free(value);
    return result;
#else
    size_t offset = 0;
    cx_byte *bytes = (cx_byte *)value;
    cx_byte *managedBytes;
    cx_string *result;
    while (offset < length) {
        cx_uint scalar;
        size_t byteCount;
        if (!cx_utf8_decode(bytes + offset, length - offset, &scalar, &byteCount)) {
            cx_uint position = offset > UINT_MAX ? UINT_MAX : (cx_uint)offset;
            free(value);
            cx_encoding_error(position);
        }
        offset += byteCount;
    }
    if (length > UINT_MAX) {
        free(value);
        cx_text_overflow();
    }
    result = cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    managedBytes = length == 0 ? CX_NULL
        : (cx_byte *)cxcore_System_Memory_Alloc((cx_uint)length);
    if (length != 0) memcpy(managedBytes, value, length);
    cxcore_System_String___constructor__2(result, (cx_uint)length, managedBytes);
    free(value);
    return result;
#endif
}

static cx_string *cx_path_run_native(
    int operation, const cx_string *path, const cx_string *basePath,
    const struct cxcore_System_String *operationName) {
    cx_path_native_call *call = (cx_path_native_call *)calloc(1, sizeof(*call));
    cx_string *result;
    if (call == NULL) cx_text_overflow();
    call->operation = operation;
    if (path != CX_NULL) call->path = cx_path_copy_native(path, &call->pathLength);
    if (basePath != CX_NULL)
        call->basePath = cx_path_copy_native(basePath, &call->basePathLength);
    cx_gc_run_blocking(cx_path_native_call_run, call);
    free(call->path);
    free(call->basePath);
    if (!call->succeeded) {
        int nativeErrorCode = call->nativeErrorCode;
        void *nativeResult = call->result;
        free(nativeResult);
        free(call);
        cx_path_throw_native_error(path, operationName, nativeErrorCode);
    }
    {
        void *nativeResult = call->result;
        size_t nativeResultLength = call->resultLength;
        free(call);
        result = cx_path_from_native(nativeResult, nativeResultLength);
    }
    return result;
}

cx_char cxcore_System_IO_Path_DirectorySeparatorChar___const_get(void) {
    CX_PATH_METADATA_INIT();
#if defined(CX_PLATFORM_WIN)
    return (cx_char)'\\';
#else
    return (cx_char)'/';
#endif
}

cx_char cxcore_System_IO_Path_AltDirectorySeparatorChar___const_get(void) {
    CX_PATH_METADATA_INIT();
#if defined(CX_PLATFORM_WIN)
    return (cx_char)'/';
#else
    return (cx_char)'/';
#endif
}

cx_char cxcore_System_IO_Path_PathSeparator___const_get(void) {
    CX_PATH_METADATA_INIT();
#if defined(CX_PLATFORM_WIN)
    return (cx_char)';';
#else
    return (cx_char)':';
#endif
}

cx_char cxcore_System_IO_Path_VolumeSeparatorChar___const_get(void) {
    CX_PATH_METADATA_INIT();
#if defined(CX_PLATFORM_WIN)
    return (cx_char)':';
#else
    return (cx_char)'/';
#endif
}

cx_string *cxcore_System_IO_Path_GetFullPath(cx_string *path) {
    CX_PATH_METADATA_INIT();
    cx_path_require(path, "path");
    if (path->_length == 0) cx_path_empty_value();
    return cx_path_run_native(CX_PATH_CALL_FULL_PATH, path, CX_NULL,
        &cx_path_operation_full_path);
}

cx_string *cxcore_System_IO_Path_GetFullPath__2(
    cx_string *path, cx_string *basePath) {
    CX_PATH_METADATA_INIT();
    cx_path_require(path, "path");
    cx_path_require(basePath, "basePath");
    if (path->_length == 0) cx_path_empty_value();
    if (!cx_path_is_fully_qualified_bytes(
            (const cx_byte *)basePath->_data, basePath->_length))
        cx_text_argument_range("basePath");
    return cx_path_run_native(CX_PATH_CALL_FULL_PATH, path, basePath,
        &cx_path_operation_full_path);
}

cx_string *cxcore_System_IO_Path_GetTempPath(void) {
    CX_PATH_METADATA_INIT();
    return cx_path_run_native(CX_PATH_CALL_TEMP_PATH, CX_NULL, CX_NULL,
        &cx_path_operation_temp_path);
}

cx_string *cxcore_System_IO_Path_GetTempFileName(void) {
    CX_PATH_METADATA_INIT();
    return cx_path_run_native(CX_PATH_CALL_TEMP_FILE, CX_NULL, CX_NULL,
        &cx_path_operation_temp_file);
}

cx_bool cxcore_System_IO_Path_IsPathRooted(cx_string *path) {
    CX_PATH_METADATA_INIT();
    cx_path_require(path, "path");
    return cx_path_is_rooted_bytes((const cx_byte *)path->_data, path->_length)
        ? CX_TRUE : CX_FALSE;
}

cx_bool cxcore_System_IO_Path_IsPathFullyQualified(cx_string *path) {
    CX_PATH_METADATA_INIT();
    cx_path_require(path, "path");
    return cx_path_is_fully_qualified_bytes(
        (const cx_byte *)path->_data, path->_length) ? CX_TRUE : CX_FALSE;
}

cx_string *cxcore_System_IO_Path_Join(
    cx_string *path1, cx_string *path2) {
    CX_PATH_METADATA_INIT();
    cx_uint leftLength = path1 == CX_NULL ? 0 : path1->_length;
    cx_uint rightLength = path2 == CX_NULL ? 0 : path2->_length;
    int addSeparator;
    cx_path_validate_optional(path1);
    cx_path_validate_optional(path2);
    if (leftLength == 0) return path2 == CX_NULL
        ? (cx_string *)cxcore_System_String_Empty___const_get()
        : (cx_string *)path2;
    if (rightLength == 0) return (cx_string *)path1;
    addSeparator = !cx_path_is_separator(((const cx_byte *)path1->_data)[leftLength - 1]) &&
        !cx_path_is_separator(((const cx_byte *)path2->_data)[0]);
    return cx_path_concat(path1, path2, addSeparator);
}

cx_string *cxcore_System_IO_Path_Combine(
    cx_string *path1, cx_string *path2) {
    CX_PATH_METADATA_INIT();
    cx_uint leftLength;
    cx_uint rightLength;
    int addSeparator;
    cx_path_require(path1, "path1");
    cx_path_require(path2, "path2");
    leftLength = path1->_length;
    rightLength = path2->_length;
    if (rightLength == 0) return (cx_string *)path1;
    if (cx_path_is_rooted_bytes((const cx_byte *)path2->_data, rightLength))
        return (cx_string *)path2;
    if (leftLength == 0) return (cx_string *)path2;
    addSeparator = !cx_path_is_separator(((const cx_byte *)path1->_data)[leftLength - 1]);
    return cx_path_concat(path1, path2, addSeparator);
}

static void cx_path_component_bounds(
    const cx_string *path, cx_uint *start, cx_uint *length) {
    const cx_byte *bytes = (const cx_byte *)path->_data;
    cx_uint end = path->_length;
    if (end != 0 && cx_path_is_separator(bytes[end - 1])) {
        *start = end;
        *length = 0;
        return;
    }
    *start = end;
    while (*start != 0 && !cx_path_is_separator(bytes[*start - 1])) --*start;
    *length = end - *start;
}

cx_string *cxcore_System_IO_Path_GetFileName(cx_string *path) {
    CX_PATH_METADATA_INIT();
    cx_uint start;
    cx_uint length;
    cx_path_require(path, "path");
    cx_path_component_bounds(path, &start, &length);
    return cx_path_substring(path, start, length);
}

cx_string *cxcore_System_IO_Path_GetExtension(cx_string *path) {
    CX_PATH_METADATA_INIT();
    cx_uint start;
    cx_uint length;
    cx_uint index;
    cx_uint dot = UINT_MAX;
    cx_path_require(path, "path");
    cx_path_component_bounds(path, &start, &length);
    for (index = 0; index < length; ++index)
        if (((const cx_byte *)path->_data)[start + index] == '.') dot = index;
    if (dot == UINT_MAX || dot == 0) return (cx_string *)cxcore_System_String_Empty___const_get();
    return cx_path_substring(path, start + dot, length - dot);
}

cx_string *cxcore_System_IO_Path_GetFileNameWithoutExtension(cx_string *path) {
    CX_PATH_METADATA_INIT();
    cx_string *name;
    cx_string *extension;
    cx_uint length;
    cx_path_require(path, "path");
    name = cxcore_System_IO_Path_GetFileName(path);
    extension = cxcore_System_IO_Path_GetExtension(path);
    length = name->_length - extension->_length;
    return cx_path_substring(name, 0, length);
}

struct cxcore_System_Nullable cxcore_System_IO_Path_GetDirectoryName(cx_string *path) {
    CX_PATH_METADATA_INIT();
    const cx_byte *bytes;
    cx_uint end;
    cx_uint index;
    cx_string *result;
    cx_path_require(path, "path");
    bytes = (const cx_byte *)path->_data;
    end = path->_length;
    while (end != 0 && cx_path_is_separator(bytes[end - 1])) --end;
    if (end == 0) return (struct cxcore_System_Nullable){0};
    if (end < path->_length) {
        result = cx_path_substring(path, 0, end);
        return cx_nullable_wrap_payload((cx_ptr)result);
    }
    index = end;
    while (index != 0 && !cx_path_is_separator(bytes[index - 1])) --index;
    if (index == 0) return (struct cxcore_System_Nullable){0};
    if (index == 1) {
        result = cx_path_substring(path, 0, 1);
        return cx_nullable_wrap_payload((cx_ptr)result);
    }
#if defined(CX_PLATFORM_WIN)
    if (index == 3 && bytes[1] == ':') {
        result = cx_path_substring(path, 0, index);
        return cx_nullable_wrap_payload((cx_ptr)result);
    }
#endif
    result = cx_path_substring(path, 0, index - 1);
    return cx_nullable_wrap_payload((cx_ptr)result);
}

cx_string *cxcore_System_IO_Path_ChangeExtension(
    cx_string *path, cx_string *extension) {
    CX_PATH_METADATA_INIT();
    cx_uint start;
    cx_uint length;
    cx_uint index;
    cx_uint baseLength;
    cx_uint extensionLength;
    cx_uint replacementLength;
    int addDot;
    cx_string *result;
    cx_byte *data;
    cx_path_require(path, "path");
    cx_path_validate_optional(extension);
    cx_path_component_bounds(path, &start, &length);
    baseLength = path->_length;
    for (index = 0; index < length; ++index) {
        if (((const cx_byte *)path->_data)[start + index] == '.' && index != 0) {
            baseLength = start + index;
            break;
        }
    }
    if (extension == CX_NULL) return cx_path_substring(path, 0, baseLength);
    extensionLength = extension->_length;
    addDot = extensionLength == 0 || ((const cx_byte *)extension->_data)[0] != '.';
    if (extensionLength > UINT_MAX - (cx_uint)addDot) cx_text_overflow();
    replacementLength = extensionLength + (cx_uint)addDot;
    if (replacementLength > UINT_MAX - baseLength) cx_text_overflow();
    result = (cx_string *)cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    data = (cx_byte *)cxcore_System_Memory_Alloc(baseLength + replacementLength);
    memcpy(data, path->_data, baseLength);
    if (addDot) {
        data[baseLength] = '.';
        if (extensionLength != 0)
            memcpy(data + baseLength + 1, extension->_data, extensionLength);
    } else {
        memcpy(data + baseLength, extension->_data, extensionLength);
    }
    cxcore_System_String___constructor__2(result, baseLength + replacementLength, data);
    return result;
}
