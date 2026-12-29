#include "cxcore.h"
#include "../Text.internal.h"
#include "../../cxio.internal.h"
#include "../../../platform.h"
#include "../../../../include/cxruntime.h"
#include "../Utf8.h"
#include "../../cxgc.h"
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
        cx_nullable_wrap_payload((cx_ptr)&cx_directory_invalid_path),
        cx_nullable_wrap_payload((cx_ptr)name));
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
            cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message),
            durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_PATH_NOT_FOUND ||
        nativeErrorCode == ERROR_FILE_NOT_FOUND) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operation),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_ACCESS_DENIED) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#else
    if (nativeErrorCode == ENOENT || nativeErrorCode == ENOTDIR) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operation),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ENAMETOOLONG) {
        struct cxcore_System_IO_PathTooLongException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_PathTooLongException___typeinfo.Size);
        cxcore_System_IO_PathTooLongException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message),
            durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == EACCES || nativeErrorCode == EPERM) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#endif
    struct cxcore_System_IO_IOException *error = cx_exception_allocate_durable(
        cxcore_System_IO_IOException___typeinfo.Size);
    cxcore_System_IO_IOException___constructor__5(error,
        cx_nullable_wrap_payload((cx_ptr)&cx_directory_error_message),
        cx_nullable_wrap_payload((cx_ptr)operation),
        cx_nullable_wrap_payload((cx_ptr)durablePath),
        cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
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

#if defined(CXCORE_TESTING)
static int cx_directory_enumerator_test_move_error;
static int cx_directory_enumerator_test_close_error;

CX_API void cx_io_test_inject_directory_enumerator_errors(
    int moveErrorCode, int closeErrorCode) {
    cx_directory_enumerator_test_move_error = moveErrorCode;
    cx_directory_enumerator_test_close_error = closeErrorCode;
}

CX_API int cx_io_test_directory_enumerator_errors_pending(void) {
    return cx_directory_enumerator_test_move_error != 0 ||
        cx_directory_enumerator_test_close_error != 0;
}
#endif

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
#if defined(CXCORE_TESTING)
    if (cx_directory_enumerator_test_move_error != 0) {
        call->result = -1;
        call->nativeErrorCode = cx_directory_enumerator_test_move_error;
        cx_directory_enumerator_test_move_error = 0;
        return;
    }
#endif
    call->result = cx_platform_directory_enumerator_next(
        call->handle, &call->name, &call->nameLength, &call->isDirectory,
        &call->isLink, &call->nativeErrorCode);
}

static void cx_directory_enumerator_close_call(void *state) {
    cx_directory_enumerator_call *call =
        (cx_directory_enumerator_call *)state;
    call->result = cx_platform_directory_enumerator_close(
        call->handle, &call->nativeErrorCode);
#if defined(CXCORE_TESTING)
    if (call->result && cx_directory_enumerator_test_close_error != 0) {
        call->result = 0;
        call->nativeErrorCode = cx_directory_enumerator_test_close_error;
        cx_directory_enumerator_test_close_error = 0;
    }
#endif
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

#if !defined(CX_USE_GENERATED_CORE)
typedef struct cx_directory_entries_frame {
    cx_directory_enumerator enumerator;
    struct cx_gc_root_handle *pathRoot;
    struct cx_gc_root_handle *nameRoot;
    struct cx_directory_entries_frame *previous;
} cx_directory_entries_frame;

typedef struct cx_directory_entries_state {
    cx_directory_entries_frame *top;
    cx_bool started;
} cx_directory_entries_state;

static cx_directory_entries_frame *cx_directory_entries_open_frame(
    cx_string *path) {
    cx_directory_entries_frame *frame;
    cx_ptr nativeHandle = cxcore_System_IO_DirectoryEnumerator_OpenNative(path);
    frame = (cx_directory_entries_frame *)calloc(1, sizeof(*frame));
    if (frame == NULL) {
        cxcore_System_IO_DirectoryEnumerator_CloseNative(nativeHandle, path);
        cx_text_overflow();
    }
    frame->enumerator._handle = nativeHandle;
    frame->enumerator._path = path;
    frame->pathRoot = cx_gc_add_root(&frame->enumerator._path,
        (cx_uint)sizeof(frame->enumerator._path));
    frame->nameRoot = cx_gc_add_root(&frame->enumerator._currentName,
        (cx_uint)sizeof(frame->enumerator._currentName));
    return frame;
}

static void cx_directory_entries_push(
    cx_directory_entries_state *state, cx_string *path) {
    cx_directory_entries_frame *frame = cx_directory_entries_open_frame(path);
    frame->previous = state->top;
    state->top = frame;
}

static void cx_directory_entries_close_frame(cx_directory_entries_frame *frame) {
    cx_directory_enumerator_call call = {0};
    call.handle = (void *)frame->enumerator._handle;
    cx_gc_run_blocking(cx_directory_enumerator_close_call, &call);
    cx_gc_remove_root(frame->nameRoot);
    cx_gc_remove_root(frame->pathRoot);
    free(frame);
}

static void cx_directory_entries_close_raw(cx_ptr handle) {
    cx_directory_entries_state *state = (cx_directory_entries_state *)handle;
    if (state == NULL) return;
    while (state->top != NULL) {
        cx_directory_entries_frame *frame = state->top;
        state->top = frame->previous;
        cx_directory_entries_close_frame(frame);
    }
    free(state);
}

cx_ptr cxcore_System_IO_DirectoryEntriesEnumerator_OpenNative(
    cx_string *path, cx_string *pattern, cx_int kind, cx_bool recursive) {
    cx_directory_entries_state *state;
    (void)path;
    (void)pattern;
    (void)kind;
    (void)recursive;
    state = (cx_directory_entries_state *)calloc(1, sizeof(*state));
    if (state == NULL) cx_text_overflow();
    return (cx_ptr)state;
}

cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_MoveNextNative(
    cx_ptr handle, cx_string *rootPath, cx_string *pattern, cx_int kind,
    cx_bool recursive, struct cxcore_System_IO_DirectoryEntriesEnumerator *owner) {
    cx_directory_entries_state *state = (cx_directory_entries_state *)handle;
    if (state == NULL) cx_text_argument_range("handle");
    if (!state->started) {
        state->started = CX_TRUE;
        cx_directory_entries_push(state, rootPath);
    }
    while (state->top != NULL) {
        cx_directory_entries_frame *frame = state->top;
        cx_string *name;
        cx_string *fullPath = CX_NULL;
        struct cx_gc_root_handle *fullPathRoot;
        int isDirectory;
        int isLink;
        if (!cxcore_System_IO_DirectoryEnumerator_MoveNextNative(
                frame->enumerator._handle, frame->enumerator._path,
                &frame->enumerator)) {
            state->top = frame->previous;
            cx_directory_entries_close_frame(frame);
            continue;
        }
        name = frame->enumerator._currentName;
        isDirectory = frame->enumerator._currentIsDirectory ? 1 : 0;
        isLink = frame->enumerator._currentIsLink ? 1 : 0;
        if (recursive && isDirectory && !isLink) {
            cx_string *childPath = CX_NULL;
            struct cx_gc_root_handle *childPathRoot = cx_gc_add_root(
                &childPath, (cx_uint)sizeof(childPath));
            childPath = cxcore_System_IO_Path_Combine(
                frame->enumerator._path, name);
            cx_directory_entries_push(state, childPath);
            cx_gc_remove_root(childPathRoot);
        }
        if (kind != 0 && ((kind == 1 && isDirectory) ||
                          (kind == 2 && !isDirectory))) {
            continue;
        }
        fullPathRoot = cx_gc_add_root(&fullPath, (cx_uint)sizeof(fullPath));
        fullPath = cxcore_System_IO_Path_Combine(frame->enumerator._path, name);
        (void)cx_gc_store_reference((cx_ptr *)&owner->_current, (cx_ptr)fullPath);
        cx_gc_remove_root(fullPathRoot);
        (void)pattern;
        return CX_TRUE;
    }
    return CX_FALSE;
}

void cxcore_System_IO_DirectoryEntriesEnumerator_CloseNative(cx_ptr handle) {
    cx_directory_entries_close_raw(handle);
}

static struct cxcore_System_IO_DirectoryEntriesEnumerator *
cx_directory_entries_create_iterator(
    cx_string *path, cx_string *pattern, cx_int kind,
    cxcore_System_IO_SearchOption option,
    struct cxcore_System_IO_DirectoryEntriesEnumerator **iteratorSlot,
    struct cx_gc_root_handle **iteratorRoot) {
    struct cx_iface_ref enumerable = cxcore_System_IO_Directory_Enumerate(
        path, pattern, kind, option);
    struct cx_gc_root_handle *enumerableRoot = cx_gc_add_root(
        &enumerable.instance, (cx_uint)sizeof(enumerable.instance));
    struct cx_gc_root_handle *enumerableOwnerRoot = cx_gc_add_root(
        &enumerable.owner, (cx_uint)sizeof(enumerable.owner));
    struct cx_iface_ref iteratorInterface =
        cxcore_System_IO_DirectoryEntriesEnumerable_GetEnumerator(
            (const struct cxcore_System_IO_DirectoryEntriesEnumerable *)enumerable.instance);
    struct cx_gc_root_handle *iteratorOwnerRoot = cx_gc_add_root(
        &iteratorInterface.owner, (cx_uint)sizeof(iteratorInterface.owner));
    *iteratorSlot =
        (struct cxcore_System_IO_DirectoryEntriesEnumerator *)iteratorInterface.instance;
    *iteratorRoot = cx_gc_add_root(iteratorSlot, (cx_uint)sizeof(*iteratorSlot));
    cx_gc_remove_root(iteratorOwnerRoot);
    cx_gc_remove_root(enumerableOwnerRoot);
    cx_gc_remove_root(enumerableRoot);
    return *iteratorSlot;
}

typedef struct cx_directory_get_entries_call {
    struct cxcore_System_IO_DirectoryEntriesEnumerator *iterator;
    struct cxcore_System_Collections_Array *array;
    cx_ptr *entries;
    struct cx_gc_root_handle *iteratorRoot;
    struct cx_gc_root_handle *arrayRoot;
    struct cx_gc_root_handle *entriesRoot;
    size_t count;
    size_t capacity;
} cx_directory_get_entries_call;

static void cx_directory_get_entries_cleanup(
    cx_directory_get_entries_call *call, int disposeIterator) {
    if (call->iterator != NULL) {
        if (disposeIterator) {
            cxcore_System_IO_DirectoryEntriesEnumerator_Dispose(call->iterator);
        } else {
            cx_directory_entries_close_raw(call->iterator->_handle);
            call->iterator->_handle = CX_NULL;
        }
    }
    if (call->iteratorRoot != NULL) cx_gc_remove_root(call->iteratorRoot);
    if (call->arrayRoot != NULL) cx_gc_remove_root(call->arrayRoot);
    if (call->entriesRoot != NULL) cx_gc_remove_root(call->entriesRoot);
    free(call->entries);
    free(call);
}

struct cxcore_System_Collections_Array *cxcore_System_IO_Directory_GetEntriesNative(
    cx_string *path, cx_string *pattern, cx_int kind,
    cxcore_System_IO_SearchOption option) {
    cx_directory_get_entries_call *call =
        (cx_directory_get_entries_call *)calloc(1, sizeof(*call));
    struct cx_exception_frame exceptionFrame;
    size_t index;
    if (call == NULL) cx_text_overflow();
    cx_exception_push(&exceptionFrame);
    if (setjmp(exceptionFrame.environment) != 0) {
        cx_exception_pop(&exceptionFrame);
        cx_directory_get_entries_cleanup(call, 0);
        CX_RETHROW();
    }
    (void)cx_directory_entries_create_iterator(path, pattern, kind, option,
        &call->iterator, &call->iteratorRoot);
    while (cxcore_System_IO_DirectoryEntriesEnumerator_MoveNext(call->iterator)) {
        if (call->count == call->capacity) {
            size_t nextCapacity = call->capacity == 0 ? 16u : call->capacity * 2u;
            cx_ptr *nextEntries;
            struct cx_gc_root_handle *nextRoot;
            if (nextCapacity < call->capacity ||
                nextCapacity > UINT_MAX / sizeof(cx_ptr)) cx_text_overflow();
            nextEntries = (cx_ptr *)calloc(nextCapacity, sizeof(cx_ptr));
            if (nextEntries == NULL) cx_text_overflow();
            if (call->count != 0)
                memcpy(nextEntries, call->entries, call->count * sizeof(cx_ptr));
            nextRoot = cx_gc_add_root(nextEntries,
                (cx_uint)(nextCapacity * sizeof(cx_ptr)));
            if (call->entriesRoot != NULL) cx_gc_remove_root(call->entriesRoot);
            free(call->entries);
            call->entries = nextEntries;
            call->entriesRoot = nextRoot;
            call->capacity = nextCapacity;
        }
        call->entries[call->count] = (cx_ptr)
            cxcore_System_IO_DirectoryEntriesEnumerator_Current___const_get(
                call->iterator);
        call->count += 1u;
    }
    cxcore_System_IO_DirectoryEntriesEnumerator_Dispose(call->iterator);
    call->iterator->_handle = CX_NULL;
    cx_gc_remove_root(call->iteratorRoot);
    call->iteratorRoot = NULL;
    if (call->count > UINT_MAX) cx_text_overflow();
    call->array = cx_array_new((cx_uint)call->count, (cx_uint)sizeof(cx_ptr));
    call->arrayRoot = cx_gc_add_root(&call->array, (cx_uint)sizeof(call->array));
    for (index = 0; index < call->count; ++index) {
        cx_ptr *slot = (cx_ptr *)cx_array_at(call->array, (cx_uint)index,
            (cx_uint)sizeof(cx_ptr));
        (void)cx_gc_store_reference(slot, call->entries[index]);
    }
    cx_gc_remove_root(call->arrayRoot);
    call->arrayRoot = NULL;
    if (call->entriesRoot != NULL) cx_gc_remove_root(call->entriesRoot);
    call->entriesRoot = NULL;
    free(call->entries);
    call->entries = NULL;
    cx_exception_pop(&exceptionFrame);
    {
        struct cxcore_System_Collections_Array *array = call->array;
        free(call);
        return array;
    }
}
#endif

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
            error, cx_nullable_wrap_payload((cx_ptr)&cx_file_system_attributes_unsupported));
        cx_exception_throw((struct cxcore_System_Exception *)error,
            __FILE__, __LINE__);
    }
}
