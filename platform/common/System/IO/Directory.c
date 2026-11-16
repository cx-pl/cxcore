#include "cxcore.h"
#include "../Text.internal.h"
#include "../../cxio.internal.h"
#include "../../../platform.h"
#include "../../../../include/cxruntime.h"
#include "../Utf8.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#if defined(CX_PLATFORM_WIN)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct cxcore_System_String cx_string;
typedef struct cxcore_System_IO_DirectoryInfo cx_directory_info;
typedef struct cxcore_System_IO_DirectoryEnumerator cx_directory_enumerator;

#if !defined(CX_USE_GENERATED_CORE)
extern void __cx_io_init_CXCORE(void);
#define CX_DIRECTORY_METADATA_INIT() __cx_io_init_CXCORE()
#else
#define CX_DIRECTORY_METADATA_INIT() ((void)0)
#endif

CX_STRING_DEF(cx_directory_operation_exists, "Directory.Exists");
CX_STRING_DEF(cx_directory_operation_create, "Directory.CreateDirectory");
CX_STRING_DEF(cx_directory_operation_delete, "Directory.Delete");
CX_STRING_DEF(cx_directory_operation_move, "Directory.Move");
CX_STRING_DEF(cx_directory_operation_get_current, "Directory.GetCurrentDirectory");
CX_STRING_DEF(cx_directory_operation_set_current, "Directory.SetCurrentDirectory");
CX_STRING_DEF(cx_directory_operation_enumerate, "Directory.Enumerate");
CX_STRING_DEF(cx_directory_operation_refresh, "FileSystemInfo.Refresh");
CX_STRING_DEF(cx_directory_operation_set_time, "FileSystemInfo.SetTime");
CX_STRING_DEF(cx_directory_operation_set_read_only, "FileSystemInfo.SetReadOnly");
CX_STRING_DEF(cx_file_system_attributes_unsupported,
    "Changing read-only state for this filesystem entry is not supported.");
CX_STRING_DEF(cx_directory_error_message, "The directory operation failed.");
CX_STRING_DEF(cx_directory_parameter_path, "path");
CX_STRING_DEF(cx_directory_parameter_source, "source");
CX_STRING_DEF(cx_directory_parameter_destination, "destination");
CX_STRING_DEF(cx_directory_domain_win32, "win32");
CX_STRING_DEF(cx_directory_domain_errno, "errno");
CX_STRING_DEF(cx_directory_invalid_path, "Path values cannot contain embedded NUL characters.");

static int cx_directory_path_component_too_long(const cx_string *path) {
#if defined(CX_PLATFORM_WIN)
    struct cxcore_System_WideString *wide;
    size_t index;
    size_t componentLength = 0;
    if (path == CX_NULL) return 0;
    wide = cxcore_System_String_ToWideString(path);
    for (index = 0; index < (size_t)wide->_length; ++index) {
        wchar_t value = ((const wchar_t *)wide->_data)[index];
        if (value == L'\\' || value == L'/') {
            componentLength = 0;
        } else if (++componentLength > 255u) {
            return 1;
        }
    }
#else
    (void)path;
#endif
    return 0;
}

static CX_NORETURN void cx_directory_invalid_value(const char *parameter) {
    const struct cxcore_System_String *name = &cx_directory_parameter_path;
    struct cxcore_System_ArgumentException *error = cx_exception_allocate_durable(
        cxcore_System_ArgumentException___typeinfo.Size);
    if (strcmp(parameter, "source") == 0) name = &cx_directory_parameter_source;
    else if (strcmp(parameter, "destination") == 0) name = &cx_directory_parameter_destination;
    cxcore_System_ArgumentException___constructor__3(error,
        &cx_directory_invalid_path, name);
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static void cx_directory_validate(const cx_string *path, const char *parameter) {
    if (path == CX_NULL) cx_text_argument_null(parameter);
    if (path->_length != 0 && path->_data == CX_NULL) cx_text_argument_range(parameter);
    if (path->_length != 0 && memchr(path->_data, 0, path->_length) != NULL)
        cx_directory_invalid_value(parameter);
}

static void *cx_directory_native_path(const cx_string *path) {
#if defined(CX_PLATFORM_WIN)
    struct cxcore_System_WideString *wide = cxcore_System_String_ToWideString(path);
    wchar_t *copy;
    if ((size_t)wide->_length > SIZE_MAX / sizeof(wchar_t) - 1u) cx_text_overflow();
    copy = (wchar_t *)malloc(((size_t)wide->_length + 1u) * sizeof(wchar_t));
    if (copy == NULL) cx_text_overflow();
    if (wide->_length != 0)
        memcpy(copy, wide->_data, (size_t)wide->_length * sizeof(wchar_t));
    copy[wide->_length] = L'\0';
    return copy;
#else
    char *copy = (char *)malloc((size_t)path->_length + 1u);
    if (copy == NULL) cx_text_overflow();
    if (path->_length != 0) memcpy(copy, path->_data, path->_length);
    copy[path->_length] = '\0';
    return copy;
#endif
}

typedef struct cx_directory_call {
    void *source;
    void *destination;
    void *result;
    size_t resultLength;
    int operation;
    int succeeded;
    int nativeErrorCode;
    int failedDestination;
    int recursive;
} cx_directory_call;

enum {
    CX_DIRECTORY_EXISTS,
    CX_DIRECTORY_CREATE,
    CX_DIRECTORY_DELETE,
    CX_DIRECTORY_MOVE,
    CX_DIRECTORY_GET_CURRENT,
    CX_DIRECTORY_SET_CURRENT
};

static void cx_directory_native_call(void *state) {
    cx_directory_call *call = (cx_directory_call *)state;
    switch (call->operation) {
    case CX_DIRECTORY_EXISTS:
        call->succeeded = cx_platform_directory_exists(call->source,
            &call->nativeErrorCode);
        break;
    case CX_DIRECTORY_CREATE:
        call->succeeded = cx_platform_directory_create(call->source,
            &call->nativeErrorCode);
        break;
    case CX_DIRECTORY_DELETE:
        call->succeeded = cx_platform_directory_delete(call->source,
            call->recursive,
            &call->nativeErrorCode);
        break;
    case CX_DIRECTORY_MOVE:
        call->succeeded = cx_platform_directory_move(call->source,
            call->destination, &call->nativeErrorCode,
            &call->failedDestination);
        break;
    case CX_DIRECTORY_GET_CURRENT:
        call->succeeded = cx_platform_directory_get_current(&call->result,
            &call->resultLength, &call->nativeErrorCode);
        break;
    default:
        call->succeeded = cx_platform_directory_set_current(call->source,
            &call->nativeErrorCode);
        break;
    }
}

static CX_NORETURN void cx_directory_throw_durable_error(
    cx_string *durablePath, const struct cxcore_System_String *operation,
    int nativeErrorCode) {
    int isPathTooLong = cx_directory_path_component_too_long(durablePath);
    const struct cxcore_System_String *domain =
#if defined(CX_PLATFORM_WIN)
        &cx_directory_domain_win32;
#else
        &cx_directory_domain_errno;
#endif
#if !defined(CX_PLATFORM_WIN)
    (void)isPathTooLong;
#endif
#if defined(CX_PLATFORM_WIN)
    if (nativeErrorCode == ERROR_FILENAME_EXCED_RANGE ||
        (isPathTooLong && (nativeErrorCode == ERROR_PATH_NOT_FOUND ||
            nativeErrorCode == ERROR_INVALID_NAME))) {
        struct cxcore_System_IO_PathTooLongException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_PathTooLongException___typeinfo.Size);
        cxcore_System_IO_PathTooLongException___constructor__5(error,
            &cx_directory_error_message, durablePath, operation, domain,
            nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_PATH_NOT_FOUND ||
        nativeErrorCode == ERROR_FILE_NOT_FOUND) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            &cx_directory_error_message, durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_ACCESS_DENIED) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, &cx_directory_error_message);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#else
    if (nativeErrorCode == ENOENT || nativeErrorCode == ENOTDIR) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            &cx_directory_error_message, durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ENAMETOOLONG) {
        struct cxcore_System_IO_PathTooLongException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_PathTooLongException___typeinfo.Size);
        cxcore_System_IO_PathTooLongException___constructor__5(error,
            &cx_directory_error_message, durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == EACCES || nativeErrorCode == EPERM) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, &cx_directory_error_message);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#endif
    struct cxcore_System_IO_IOException *error = cx_exception_allocate_durable(
        cxcore_System_IO_IOException___typeinfo.Size);
    cxcore_System_IO_IOException___constructor__5(error,
        &cx_directory_error_message, operation, durablePath, domain, nativeErrorCode);
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static CX_NORETURN void cx_directory_throw_error(
    const cx_string *path, const struct cxcore_System_String *operation,
    int nativeErrorCode) {
    cx_string *durablePath = path == CX_NULL ? CX_NULL
        : (cx_string *)cx_exception_copy_durable((cx_ptr)path);
    cx_directory_throw_durable_error(durablePath, operation, nativeErrorCode);
}

static cx_string *cx_directory_from_native(void *value, size_t length) {
#if defined(CX_PLATFORM_WIN)
    struct cxcore_System_WideString *wide;
    cx_string *result;
    if (length > UINT_MAX) { free(value); cx_text_overflow(); }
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
    if (length > UINT_MAX) { free(value); cx_text_overflow(); }
    result = cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    managedBytes = length == 0 ? CX_NULL
        : (cx_byte *)cxcore_System_Memory_Alloc((cx_uint)length);
    if (length != 0) memcpy(managedBytes, value, length);
    cxcore_System_String___constructor__2(result, (cx_uint)length, managedBytes);
    free(value);
    return result;
#endif
}

static int cx_directory_run(
    int operation, const cx_string *source, const cx_string *destination,
    const struct cxcore_System_String *operationName, cx_string **stringResult) {
    cx_directory_call *call = (cx_directory_call *)calloc(1, sizeof(*call));
    cx_string *sourceRoot = (cx_string *)source;
    cx_string *destinationRoot = (cx_string *)destination;
    struct cx_gc_root_handle *sourceRootHandle;
    struct cx_gc_root_handle *destinationRootHandle = NULL;
    int succeeded;
    int errorCode;
    cx_string *durableErrorPath = NULL;
    if (call == NULL) cx_text_overflow();
    sourceRootHandle = cx_gc_add_root(&sourceRoot, (cx_uint)sizeof(sourceRoot));
    if (destinationRoot != CX_NULL) {
        destinationRootHandle = cx_gc_add_root(
            &destinationRoot, (cx_uint)sizeof(destinationRoot));
    }
    call->operation = operation;
    if (sourceRoot != CX_NULL)
        call->source = cx_directory_native_path(sourceRoot);
    if (destinationRoot != CX_NULL)
        call->destination = cx_directory_native_path(destinationRoot);
    cx_gc_run_blocking(cx_directory_native_call, call);
    free(call->source);
    free(call->destination);
    succeeded = call->succeeded;
    errorCode = call->nativeErrorCode;
    if (operation == CX_DIRECTORY_GET_CURRENT && succeeded) {
        void *nativeResult = call->result;
        size_t nativeResultLength = call->resultLength;
        free(call);
        if (destinationRootHandle != NULL)
            cx_gc_remove_root(destinationRootHandle);
        cx_gc_remove_root(sourceRootHandle);
        *stringResult = cx_directory_from_native(nativeResult, nativeResultLength);
        return 1;
    }
    if (!succeeded && operation != CX_DIRECTORY_EXISTS) {
        void *nativeResult = call->result;
        cx_string *errorPath = call->failedDestination &&
            destinationRoot != CX_NULL ? destinationRoot : sourceRoot;
        durableErrorPath = errorPath == CX_NULL ? CX_NULL
            : (cx_string *)cx_exception_copy_durable((cx_ptr)errorPath);
        free(nativeResult);
        free(call);
        if (destinationRootHandle != NULL)
            cx_gc_remove_root(destinationRootHandle);
        cx_gc_remove_root(sourceRootHandle);
        cx_directory_throw_durable_error(durableErrorPath, operationName,
            errorCode);
    }
    free(call->result);
    free(call);
    if (destinationRootHandle != NULL)
        cx_gc_remove_root(destinationRootHandle);
    cx_gc_remove_root(sourceRootHandle);
    return succeeded;
}

cx_bool cxcore_System_IO_Directory_Exists(cx_string *path) {
    CX_DIRECTORY_METADATA_INIT();
    if (path == CX_NULL || (path->_length != 0 &&
        (path->_data == CX_NULL || memchr(path->_data, 0, path->_length) != NULL)))
        return CX_FALSE;
    return cx_directory_run(CX_DIRECTORY_EXISTS, path, CX_NULL,
        &cx_directory_operation_exists, NULL) ? CX_TRUE : CX_FALSE;
}

cx_directory_info *cxcore_System_IO_Directory_CreateDirectory(cx_string *path) {
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_info *result;
    cx_directory_validate(path, "path");
    (void)cx_directory_run(CX_DIRECTORY_CREATE, path, CX_NULL,
        &cx_directory_operation_create, NULL);
    result = (cx_directory_info *)cxcore_System_Memory_Alloc(
        (cx_uint)sizeof(*result));
    cxcore_System_IO_DirectoryInfo___constructor(result, path);
    return result;
}

static void cx_directory_delete_path(cx_string *path, int recursive) {
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(path, "path");
    cx_directory_call *call = (cx_directory_call *)calloc(1, sizeof(*call));
    if (call == NULL) cx_text_overflow();
    call->operation = CX_DIRECTORY_DELETE;
    call->recursive = recursive ? 1 : 0;
    call->source = cx_directory_native_path(path);
    cx_gc_run_blocking(cx_directory_native_call, call);
    free(call->source);
    if (!call->succeeded) {
        int errorCode = call->nativeErrorCode;
        free(call);
        cx_directory_throw_error(path, &cx_directory_operation_delete, errorCode);
    }
    free(call);
}

void cxcore_System_IO_Directory_Delete(cx_string *path) {
    cx_directory_delete_path(path, 0);
}

void cxcore_System_IO_Directory_Delete__2(cx_string *path, cx_bool recursive) {
    cx_directory_delete_path(path, recursive ? 1 : 0);
}

void cxcore_System_IO_Directory_Move(cx_string *source, cx_string *destination) {
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(source, "source");
    cx_directory_validate(destination, "destination");
    (void)cx_directory_run(CX_DIRECTORY_MOVE, source, destination,
        &cx_directory_operation_move, NULL);
}

cx_string *cxcore_System_IO_Directory_GetCurrentDirectory(void) {
    cx_string *result = CX_NULL;
    CX_DIRECTORY_METADATA_INIT();
    (void)cx_directory_run(CX_DIRECTORY_GET_CURRENT, CX_NULL, CX_NULL,
        &cx_directory_operation_get_current, &result);
    return result;
}

void cxcore_System_IO_Directory_SetCurrentDirectory(cx_string *path) {
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(path, "path");
    (void)cx_directory_run(CX_DIRECTORY_SET_CURRENT, path, CX_NULL,
        &cx_directory_operation_set_current, NULL);
}

typedef struct cx_directory_enumerator_call {
    void *path;
    void *handle;
    void *name;
    size_t nameLength;
    int isDirectory;
    int isLink;
    int result;
    int nativeErrorCode;
} cx_directory_enumerator_call;

static void cx_directory_enumerator_open_call(void *state) {
    cx_directory_enumerator_call *call =
        (cx_directory_enumerator_call *)state;
    call->handle = cx_platform_directory_enumerator_open(
        call->path, &call->nativeErrorCode);
    call->result = call->handle != NULL;
}

static void cx_directory_enumerator_next_call(void *state) {
    cx_directory_enumerator_call *call =
        (cx_directory_enumerator_call *)state;
    call->result = cx_platform_directory_enumerator_next(
        call->handle, &call->name, &call->nameLength, &call->isDirectory,
        &call->isLink, &call->nativeErrorCode);
}

static void cx_directory_enumerator_close_call(void *state) {
    cx_directory_enumerator_call *call =
        (cx_directory_enumerator_call *)state;
    call->result = cx_platform_directory_enumerator_close(
        call->handle, &call->nativeErrorCode);
}

cx_ptr cxcore_System_IO_DirectoryEnumerator_OpenNative(cx_string *path) {
    cx_directory_enumerator_call *call;
    void *nativePath;
    void *handle;
    int errorCode;
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(path, "path");
    nativePath = cx_directory_native_path(path);
    call = (cx_directory_enumerator_call *)calloc(1, sizeof(*call));
    if (call == NULL) { free(nativePath); cx_text_overflow(); }
    call->path = nativePath;
    cx_gc_run_blocking(cx_directory_enumerator_open_call, call);
    free(nativePath);
    handle = call->handle;
    errorCode = call->nativeErrorCode;
    free(call);
    if (handle == NULL)
        cx_directory_throw_error(path, &cx_directory_operation_enumerate, errorCode);
    return (cx_ptr)handle;
}

cx_bool cxcore_System_IO_DirectoryEnumerator_MoveNextNative(
    cx_ptr handle, cx_string *path, cx_directory_enumerator *owner) {
    cx_directory_enumerator_call *call;
    cx_string *name;
    int result;
    int errorCode;
    CX_DIRECTORY_METADATA_INIT();
    if (handle == CX_NULL) cx_text_argument_range("handle");
    cx_directory_validate(path, "path");
    call = (cx_directory_enumerator_call *)calloc(1, sizeof(*call));
    if (call == NULL) cx_text_overflow();
    call->handle = (void *)handle;
    cx_gc_run_blocking(cx_directory_enumerator_next_call, call);
    result = call->result;
    errorCode = call->nativeErrorCode;
    if (result > 0) {
        void *nativeName = call->name;
        size_t nativeNameLength = call->nameLength;
        int isDirectory = call->isDirectory;
        int isLink = call->isLink;
        free(call);
        name = cx_directory_from_native(nativeName, nativeNameLength);
        (void)cx_gc_store_reference((cx_ptr *)&owner->_currentName, (cx_ptr)name);
        owner->_currentIsDirectory = isDirectory ? CX_TRUE : CX_FALSE;
        owner->_currentIsLink = isLink ? CX_TRUE : CX_FALSE;
        return CX_TRUE;
    }
    free(call->name);
    free(call);
    if (result < 0)
        cx_directory_throw_error(path, &cx_directory_operation_enumerate, errorCode);
    (void)cx_gc_store_reference((cx_ptr *)&owner->_currentName, CX_NULL);
    owner->_currentIsDirectory = CX_FALSE;
    owner->_currentIsLink = CX_FALSE;
    return CX_FALSE;
}

void cxcore_System_IO_DirectoryEnumerator_CloseNative(
    cx_ptr handle, cx_string *path) {
    cx_directory_enumerator_call *call;
    int succeeded;
    int errorCode;
    CX_DIRECTORY_METADATA_INIT();
    if (handle == CX_NULL) return;
    call = (cx_directory_enumerator_call *)calloc(1, sizeof(*call));
    if (call == NULL) cx_text_overflow();
    call->handle = (void *)handle;
    cx_gc_run_blocking(cx_directory_enumerator_close_call, call);
    succeeded = call->result;
    errorCode = call->nativeErrorCode;
    free(call);
    if (!succeeded)
        cx_directory_throw_error(path, &cx_directory_operation_enumerate, errorCode);
}

cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_IsCaseSensitiveNative(void) {
#if defined(CX_PLATFORM_WIN)
    return CX_FALSE;
#else
    return CX_TRUE;
#endif
}

typedef struct cx_file_system_info_call {
    void *path;
    int directoryKind;
    uint32_t attributes;
    uint64_t length;
    int64_t creationTimeMs;
    int64_t lastAccessTimeMs;
    int64_t lastWriteTimeMs;
    int result;
    int nativeErrorCode;
} cx_file_system_info_call;

static void cx_file_system_info_native_call(void *state) {
    cx_file_system_info_call *call = (cx_file_system_info_call *)state;
    call->result = cx_platform_file_system_info(
        call->path, call->directoryKind, &call->attributes, &call->length,
        &call->creationTimeMs, &call->lastAccessTimeMs, &call->lastWriteTimeMs,
        &call->nativeErrorCode);
}

void cxcore_System_IO_FileSystemInfo_RefreshNative(
    cx_string *path, struct cxcore_System_IO_FileSystemInfo *owner) {
    cx_file_system_info_call *call;
    void *nativePath;
    int result;
    int errorCode;
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(path, "path");
    nativePath = cx_directory_native_path(path);
    call = (cx_file_system_info_call *)calloc(1, sizeof(*call));
    if (call == NULL) { free(nativePath); cx_text_overflow(); }
    call->path = nativePath;
    call->directoryKind = owner->_directoryKind ? 1 : 0;
    cx_gc_run_blocking(cx_file_system_info_native_call, call);
    free(nativePath);
    result = call->result;
    errorCode = call->nativeErrorCode;
    if (result > 0) {
        owner->_exists = CX_TRUE;
        owner->_isReadOnly = (call->attributes & 1u) != 0
            ? CX_TRUE : CX_FALSE;
        owner->_attributes = (cxcore_System_IO_FileAttributes)call->attributes;
        owner->_length = (cx_long)call->length;
        owner->_creationTimeUtc._milliseconds = (cx_long)call->creationTimeMs;
        owner->_creationTimeUtc._offset = 0;
        owner->_lastAccessTimeUtc._milliseconds = (cx_long)call->lastAccessTimeMs;
        owner->_lastAccessTimeUtc._offset = 0;
        owner->_lastWriteTimeUtc._milliseconds = (cx_long)call->lastWriteTimeMs;
        owner->_lastWriteTimeUtc._offset = 0;
        free(call);
        return;
    }
    free(call);
    owner->_exists = CX_FALSE;
    owner->_isReadOnly = CX_FALSE;
    owner->_attributes = (cxcore_System_IO_FileAttributes)0;
    owner->_length = 0;
    owner->_creationTimeUtc._milliseconds = 0;
    owner->_creationTimeUtc._offset = 0;
    owner->_lastAccessTimeUtc._milliseconds = 0;
    owner->_lastAccessTimeUtc._offset = 0;
    owner->_lastWriteTimeUtc._milliseconds = 0;
    owner->_lastWriteTimeUtc._offset = 0;
    if (errorCode == 0) return;
#if defined(CX_PLATFORM_WIN)
    if (errorCode == ERROR_FILE_NOT_FOUND || errorCode == ERROR_PATH_NOT_FOUND ||
        errorCode == ERROR_ACCESS_DENIED)
        return;
#else
    if (errorCode == ENOENT || errorCode == ENOTDIR ||
        errorCode == EACCES || errorCode == EPERM)
        return;
#endif
    cx_directory_throw_error(path, &cx_directory_operation_refresh, errorCode);
}

typedef struct cx_file_system_set_time_call {
    void *path;
    int directoryKind;
    int timeKind;
    int64_t milliseconds;
    int succeeded;
    int nativeErrorCode;
} cx_file_system_set_time_call;

static void cx_file_system_set_time_native_call(void *state) {
    cx_file_system_set_time_call *call = (cx_file_system_set_time_call *)state;
    call->succeeded = cx_platform_file_system_set_time(
        call->path, call->directoryKind, call->timeKind, call->milliseconds,
        &call->nativeErrorCode);
}

void cxcore_System_IO_FileSystemInfo_SetTimestampNative(
    cx_string *path, cx_bool directoryKind, cx_int timeKind,
    cx_long milliseconds) {
    cx_file_system_set_time_call *call;
    void *nativePath;
    int succeeded;
    int errorCode;
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(path, "path");
    if (timeKind < 0 || timeKind > 1) cx_text_argument_range("timeKind");
    nativePath = cx_directory_native_path(path);
    call = (cx_file_system_set_time_call *)calloc(1, sizeof(*call));
    if (call == NULL) { free(nativePath); cx_text_overflow(); }
    call->path = nativePath;
    call->directoryKind = directoryKind ? 1 : 0;
    call->timeKind = timeKind;
    call->milliseconds = milliseconds;
    cx_gc_run_blocking(cx_file_system_set_time_native_call, call);
    free(nativePath);
    succeeded = call->succeeded;
    errorCode = call->nativeErrorCode;
    free(call);
    if (!succeeded)
        cx_directory_throw_error(path, &cx_directory_operation_set_time, errorCode);
}

typedef struct cx_file_system_set_read_only_call {
    void *path;
    int directoryKind;
    int readOnly;
    int succeeded;
    int nativeErrorCode;
} cx_file_system_set_read_only_call;

static void cx_file_system_set_read_only_native_call(void *state) {
    cx_file_system_set_read_only_call *call =
        (cx_file_system_set_read_only_call *)state;
    call->succeeded = cx_platform_file_system_set_read_only(
        call->path, call->directoryKind, call->readOnly,
        &call->nativeErrorCode);
}

void cxcore_System_IO_FileSystemInfo_SetReadOnlyNative(
    cx_string *path, cx_bool directoryKind, cx_bool readOnly) {
    cx_file_system_set_read_only_call *call;
    void *nativePath;
    int succeeded;
    int errorCode;
    CX_DIRECTORY_METADATA_INIT();
    cx_directory_validate(path, "path");
    nativePath = cx_directory_native_path(path);
    call = (cx_file_system_set_read_only_call *)calloc(1, sizeof(*call));
    if (call == NULL) { free(nativePath); cx_text_overflow(); }
    call->path = nativePath;
    call->directoryKind = directoryKind ? 1 : 0;
    call->readOnly = readOnly ? 1 : 0;
    cx_gc_run_blocking(cx_file_system_set_read_only_native_call, call);
    free(nativePath);
    succeeded = call->succeeded;
    errorCode = call->nativeErrorCode;
    free(call);
    if (!succeeded) {
#if defined(CX_PLATFORM_WIN)
        if (errorCode != ERROR_NOT_SUPPORTED)
            cx_directory_throw_error(path,
                &cx_directory_operation_set_read_only, errorCode);
#else
        if (errorCode != ENOTSUP)
            cx_directory_throw_error(path,
                &cx_directory_operation_set_read_only, errorCode);
#endif
        struct cxcore_System_NotSupportedException *error =
            cx_exception_allocate_durable(
                cxcore_System_NotSupportedException___typeinfo.Size);
        cxcore_System_NotSupportedException___constructor__2(
            error, &cx_file_system_attributes_unsupported);
        cx_exception_throw((struct cxcore_System_Exception *)error,
            __FILE__, __LINE__);
    }
}
