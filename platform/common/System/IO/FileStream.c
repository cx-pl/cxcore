#include "cxcore.h"
#include "../Text.internal.h"
#include "../../cxio.internal.h"
#include "../../../platform.h"
#include "../../../../include/cxruntime.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#if defined(CX_PLATFORM_WIN)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct cxcore_System_String cx_string;
typedef struct cxcore_System_Collections_Array cx_array;

#if defined(CXCORE_TESTING)
static int cx_file_stream_test_mode;
static size_t cx_file_stream_test_amount;

void cx_io_test_inject_file_stream_failure(int mode, size_t amount) {
    cx_file_stream_test_mode = mode;
    cx_file_stream_test_amount = amount;
}

int cx_io_test_take_file_stream_failure(int mode, size_t *amount) {
    if (cx_file_stream_test_mode != mode) return 0;
    if (amount != NULL) *amount = cx_file_stream_test_amount;
    cx_file_stream_test_mode = 0;
    cx_file_stream_test_amount = 0;
    return 1;
}
#endif

CX_STRING_DEF(cx_filestream_error_message, "The file stream operation failed.");
CX_STRING_DEF(cx_filestream_operation_open, "FileStream.Open");
CX_STRING_DEF(cx_filestream_operation_close, "FileStream.Close");
CX_STRING_DEF(cx_filestream_operation_read, "FileStream.Read");
CX_STRING_DEF(cx_filestream_operation_write, "FileStream.Write");
CX_STRING_DEF(cx_filestream_operation_seek, "FileStream.Seek");
CX_STRING_DEF(cx_filestream_operation_length, "FileStream.Length");
CX_STRING_DEF(cx_filestream_operation_set_length, "FileStream.SetLength");
CX_STRING_DEF(cx_filestream_operation_flush, "FileStream.Flush");
CX_STRING_DEF(cx_filestream_operation_position, "FileStream.Position");
CX_STRING_DEF(cx_filestream_parameter_path, "path");
CX_STRING_DEF(cx_filestream_invalid_path, "Path values cannot contain embedded NUL characters.");
CX_STRING_DEF(cx_filestream_domain_win32, "win32");
CX_STRING_DEF(cx_filestream_domain_errno, "errno");

enum {
    CX_FILESTREAM_OPEN,
    CX_FILESTREAM_CLOSE,
    CX_FILESTREAM_LENGTH,
    CX_FILESTREAM_POSITION,
    CX_FILESTREAM_SEEK,
    CX_FILESTREAM_SET_LENGTH,
    CX_FILESTREAM_FLUSH,
    CX_FILESTREAM_READ,
    CX_FILESTREAM_WRITE
};

typedef struct cx_filestream_call {
    void *handle;
    void *path;
    size_t pathLength;
    void *buffer;
    size_t bufferLength;
    int operation;
    int mode;
    int access;
    int share;
    int origin;
    int succeeded;
    int nativeErrorCode;
    int isMissingDirectory;
    int isPathTooLong;
    size_t readCount;
    int64_t offset;
    int64_t result;
    void *resultHandle;
} cx_filestream_call;

static void *cx_filestream_native_path(const cx_string *path, size_t *length) {
#if defined(CX_PLATFORM_WIN)
    struct cxcore_System_WideString *wide = cxcore_System_String_ToWideString(path);
    wchar_t *copy;
    *length = (size_t)wide->_length;
    if (*length > SIZE_MAX / sizeof(wchar_t) - 1u) cx_text_overflow();
    copy = (wchar_t *)malloc((*length + 1u) * sizeof(wchar_t));
    if (copy == NULL) cx_text_overflow();
    if (*length != 0) memcpy(copy, wide->_data, *length * sizeof(wchar_t));
    copy[*length] = L'\0';
    return copy;
#else
    char *copy;
    *length = (size_t)path->_length;
    copy = (char *)malloc(*length + 1u);
    if (copy == NULL) cx_text_overflow();
    if (*length != 0) memcpy(copy, path->_data, *length);
    copy[*length] = '\0';
    return copy;
#endif
}

static void cx_filestream_native_call(void *state) {
    cx_filestream_call *call = (cx_filestream_call *)state;
    switch (call->operation) {
    case CX_FILESTREAM_OPEN:
#if defined(CXCORE_TESTING)
        {
            size_t ignored;
            if (cx_io_test_take_file_stream_failure(
                    CX_IO_TEST_FILE_STREAM_ACCESS_DENIED, &ignored)) {
                call->succeeded = 0;
#if defined(CX_PLATFORM_WIN)
                call->nativeErrorCode = ERROR_ACCESS_DENIED;
#else
                call->nativeErrorCode = EACCES;
#endif
                break;
            }
        }
#endif
        call->succeeded = cx_platform_file_stream_open(call->path, call->mode,
            call->access, call->share, &call->resultHandle,
            &call->nativeErrorCode, &call->isMissingDirectory,
            &call->isPathTooLong);
#if defined(CXCORE_TESTING)
        {
            size_t ignored;
            if (call->succeeded && cx_io_test_take_file_stream_failure(
                    CX_IO_TEST_FILE_STREAM_OPEN_FAIL_AFTER_ACQUIRE, &ignored)) {
                (void)cx_platform_file_stream_close(
                    call->resultHandle, &call->nativeErrorCode);
                call->resultHandle = NULL;
                call->succeeded = 0;
#if defined(CX_PLATFORM_WIN)
                call->nativeErrorCode = ERROR_GEN_FAILURE;
#else
                call->nativeErrorCode = EIO;
#endif
            }
        }
#endif
        break;
    case CX_FILESTREAM_CLOSE:
        call->succeeded = cx_platform_file_stream_close(call->handle,
            &call->nativeErrorCode);
#if defined(CXCORE_TESTING)
        {
            size_t ignored;
            if (cx_io_test_take_file_stream_failure(
                    CX_IO_TEST_FILE_STREAM_CLOSE_FAIL, &ignored)) {
                call->succeeded = 0;
#if defined(CX_PLATFORM_WIN)
                call->nativeErrorCode = ERROR_GEN_FAILURE;
#else
                call->nativeErrorCode = EIO;
#endif
            }
        }
#endif
        break;
    case CX_FILESTREAM_LENGTH:
        call->succeeded = cx_platform_file_stream_length(call->handle,
            &call->result, &call->nativeErrorCode);
        break;
    case CX_FILESTREAM_POSITION:
        call->succeeded = cx_platform_file_stream_position(call->handle,
            &call->result, &call->nativeErrorCode);
        break;
    case CX_FILESTREAM_SEEK:
        call->succeeded = cx_platform_file_stream_seek(call->handle,
            call->offset, call->origin, &call->result, &call->nativeErrorCode);
        break;
    case CX_FILESTREAM_SET_LENGTH:
        call->succeeded = cx_platform_file_stream_set_length(call->handle,
            call->offset, &call->nativeErrorCode);
        break;
    case CX_FILESTREAM_FLUSH:
        call->succeeded = cx_platform_file_stream_flush(call->handle,
            &call->nativeErrorCode);
#if defined(CXCORE_TESTING)
        {
            size_t ignored;
            if (call->succeeded && cx_io_test_take_file_stream_failure(
                    CX_IO_TEST_FILE_STREAM_FLUSH_FAIL, &ignored)) {
                call->succeeded = 0;
#if defined(CX_PLATFORM_WIN)
                call->nativeErrorCode = ERROR_WRITE_FAULT;
#else
                call->nativeErrorCode = EIO;
#endif
            }
        }
#endif
        break;
    case CX_FILESTREAM_READ:
#if defined(CXCORE_TESTING)
        {
            size_t amount;
            if (cx_io_test_take_file_stream_failure(
                    CX_IO_TEST_FILE_STREAM_SHORT_READ, &amount) &&
                call->bufferLength > amount) {
                call->bufferLength = amount;
            }
        }
#endif
        call->succeeded = cx_platform_file_stream_read(call->handle,
            call->buffer, call->bufferLength, &call->readCount,
            &call->nativeErrorCode);
        break;
    default:
#if defined(CXCORE_TESTING)
        {
            size_t amount;
            if (cx_io_test_take_file_stream_failure(
                    CX_IO_TEST_FILE_STREAM_DISK_FULL_AFTER_WRITE, &amount)) {
                if (amount > call->bufferLength) amount = call->bufferLength;
                call->succeeded = cx_platform_file_stream_write(call->handle,
                    call->buffer, amount, &call->nativeErrorCode);
                if (call->succeeded) {
                    call->succeeded = 0;
#if defined(CX_PLATFORM_WIN)
                    call->nativeErrorCode = ERROR_DISK_FULL;
#else
                    call->nativeErrorCode = ENOSPC;
#endif
                }
                break;
            }
        }
#endif
        call->succeeded = cx_platform_file_stream_write(call->handle,
            call->buffer, call->bufferLength, &call->nativeErrorCode);
        break;
    }
}

static const struct cxcore_System_String *cx_filestream_operation_name(int operation) {
    switch (operation) {
    case CX_FILESTREAM_OPEN: return &cx_filestream_operation_open;
    case CX_FILESTREAM_CLOSE: return &cx_filestream_operation_close;
    case CX_FILESTREAM_LENGTH: return &cx_filestream_operation_length;
    case CX_FILESTREAM_POSITION: return &cx_filestream_operation_position;
    case CX_FILESTREAM_SEEK: return &cx_filestream_operation_seek;
    case CX_FILESTREAM_SET_LENGTH: return &cx_filestream_operation_set_length;
    case CX_FILESTREAM_FLUSH: return &cx_filestream_operation_flush;
    case CX_FILESTREAM_READ: return &cx_filestream_operation_read;
    default: return &cx_filestream_operation_write;
    }
}

static CX_NORETURN void cx_filestream_throw_error(
    cx_string *durablePath, int operation, int nativeErrorCode,
    int isMissingDirectory, int isPathTooLong) {
    const struct cxcore_System_String *domain =
#if defined(CX_PLATFORM_WIN)
        &cx_filestream_domain_win32;
#else
        &cx_filestream_domain_errno;
#endif
    const struct cxcore_System_String *operationName =
        cx_filestream_operation_name(operation);
#if defined(CX_PLATFORM_WIN)
    (void)isMissingDirectory;
#endif
#if defined(CX_PLATFORM_WIN)
    if (nativeErrorCode == ERROR_FILENAME_EXCED_RANGE || isPathTooLong) {
        struct cxcore_System_IO_PathTooLongException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_PathTooLongException___typeinfo.Size);
        cxcore_System_IO_PathTooLongException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
            durablePath, operationName, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (operation == CX_FILESTREAM_OPEN && nativeErrorCode == ERROR_FILE_NOT_FOUND) {
        struct cxcore_System_IO_FileNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_FileNotFoundException___typeinfo.Size);
        cxcore_System_IO_FileNotFoundException___constructor__6(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operationName),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (operation == CX_FILESTREAM_OPEN && nativeErrorCode == ERROR_PATH_NOT_FOUND) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operationName),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_ACCESS_DENIED) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#else
    if (operation == CX_FILESTREAM_OPEN && nativeErrorCode == ENOENT &&
        !isMissingDirectory) {
        struct cxcore_System_IO_FileNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_FileNotFoundException___typeinfo.Size);
        cxcore_System_IO_FileNotFoundException___constructor__6(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operationName),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (operation == CX_FILESTREAM_OPEN &&
        (nativeErrorCode == ENOTDIR || isMissingDirectory)) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operationName),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ENAMETOOLONG || isPathTooLong) {
        struct cxcore_System_IO_PathTooLongException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_PathTooLongException___typeinfo.Size);
        cxcore_System_IO_PathTooLongException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
            durablePath, operationName, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == EACCES || nativeErrorCode == EPERM) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#endif
    struct cxcore_System_IO_IOException *error = cx_exception_allocate_durable(
        cxcore_System_IO_IOException___typeinfo.Size);
    cxcore_System_IO_IOException___constructor__5(error,
        cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message),
        cx_nullable_wrap_payload((cx_ptr)operationName),
        cx_nullable_wrap_payload((cx_ptr)durablePath),
        cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static CX_NORETURN void cx_filestream_not_supported(void) {
    struct cxcore_System_NotSupportedException *error =
        cx_exception_allocate_durable(cxcore_System_NotSupportedException___typeinfo.Size);
    cxcore_System_NotSupportedException___constructor__2(
        error, cx_nullable_wrap_payload((cx_ptr)&cx_filestream_error_message));
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static void cx_filestream_validate_path(const cx_string *path) {
    if (path == CX_NULL) cx_text_argument_null("path");
    if (path->_length != 0 && path->_data == CX_NULL) cx_text_argument_range("path");
    if (path->_length != 0 && memchr(path->_data, 0, path->_length) != NULL) {
        struct cxcore_System_ArgumentException *error = cx_exception_allocate_durable(
            cxcore_System_ArgumentException___typeinfo.Size);
        cxcore_System_ArgumentException___constructor__3(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_filestream_invalid_path),
            cx_nullable_wrap_payload((cx_ptr)&cx_filestream_parameter_path));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
}

static void cx_filestream_validate_options(int mode, int access, int share) {
    if (mode < 0 || mode > 5) cx_text_argument_range("mode");
    if (access < 0 || access > 2) cx_text_argument_range("access");
    if (share < 0 || (share & ~7) != 0) cx_text_argument_range("share");
    if ((mode == 1 || mode == 4) && access == 0)
        cx_text_argument_range("access");
    if (mode == 5 && access != 1) cx_text_argument_range("access");
#if !defined(CX_PLATFORM_WIN)
    if (share != 0 && !(share == 1 && access == 0))
        cx_filestream_not_supported();
#endif
}

static void cx_filestream_call_path(
    cx_filestream_call *call, const cx_string *path) {
    cx_string *pathRoot = (cx_string *)path;
    struct cx_gc_root_handle *root = cx_gc_add_root(
        &pathRoot, (cx_uint)sizeof(pathRoot));
    call->path = cx_filestream_native_path(pathRoot, &call->pathLength);
    cx_gc_remove_root(root);
}

static int cx_filestream_run(
    cx_filestream_call *call, cx_string *managedPath,
    cx_string **durableErrorPath) {
    void *nativePath = call->path;
    cx_string *pathRoot = managedPath;
    struct cx_gc_root_handle *pathRootHandle = cx_gc_add_root(
        &pathRoot, (cx_uint)sizeof(pathRoot));
    cx_gc_run_blocking(cx_filestream_native_call, call);
    free(nativePath);
    *durableErrorPath = call->succeeded || pathRoot == CX_NULL ? CX_NULL
        : (cx_string *)cx_exception_copy_durable((cx_ptr)pathRoot);
    cx_gc_remove_root(pathRootHandle);
    return call->succeeded;
}

static void cx_filestream_run_or_throw(
    cx_filestream_call *call, cx_string *path) {
    cx_string *durableErrorPath;
    if (!cx_filestream_run(call, path, &durableErrorPath))
    cx_filestream_throw_error(durableErrorPath, call->operation,
        call->nativeErrorCode, call->isMissingDirectory,
        call->isPathTooLong);
}

cx_ptr cxcore_System_IO_FileStream_OpenNative(
    cx_string *path, cx_int mode, cx_int access, cx_int share) {
    cx_filestream_call call = { 0 };
    cx_ptr result;
    cx_filestream_validate_path(path);
    cx_filestream_validate_options(mode, access, share);
    call.operation = CX_FILESTREAM_OPEN;
    call.mode = mode;
    call.access = access;
    call.share = share;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
    result = call.resultHandle;
    return result;
}

void cxcore_System_IO_FileStream_CloseNative(cx_ptr handle, cx_string *path) {
    cx_filestream_call call = { 0 };
    call.operation = CX_FILESTREAM_CLOSE;
    call.handle = handle;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
}

static int64_t cx_filestream_get_value(
    cx_ptr handle, cx_string *path, int operation) {
    cx_filestream_call call = { 0 };
    call.operation = operation;
    call.handle = handle;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
    return call.result;
}

int64_t cxcore_System_IO_FileStream_GetLengthNative(cx_ptr handle, cx_string *path) {
    return cx_filestream_get_value(handle, path, CX_FILESTREAM_LENGTH);
}

int64_t cxcore_System_IO_FileStream_GetPositionNative(cx_ptr handle, cx_string *path) {
    return cx_filestream_get_value(handle, path, CX_FILESTREAM_POSITION);
}

int64_t cxcore_System_IO_FileStream_SeekNative(
    cx_ptr handle, int64_t offset, cx_int origin, cx_string *path) {
    cx_filestream_call call = { 0 };
    call.operation = CX_FILESTREAM_SEEK;
    call.handle = handle;
    call.offset = offset;
    call.origin = origin;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
    return call.result;
}

void cxcore_System_IO_FileStream_SetLengthNative(
    cx_ptr handle, int64_t length, cx_string *path) {
    cx_filestream_call call = { 0 };
    call.operation = CX_FILESTREAM_SET_LENGTH;
    call.handle = handle;
    call.offset = length;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
}

void cxcore_System_IO_FileStream_FlushNative(cx_ptr handle, cx_string *path) {
    cx_filestream_call call = { 0 };
    call.operation = CX_FILESTREAM_FLUSH;
    call.handle = handle;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
}

static cx_int cx_filestream_read(
    cx_ptr handle, cx_string *path, cx_array *array, cx_uint offset, cx_uint count) {
    cx_filestream_call call = { 0 };
    struct cx_gc_root_handle *root;
    cx_string *durableErrorPath;
    if (count == 0) return 0;
    if (count > INT_MAX) count = INT_MAX;
    call.operation = CX_FILESTREAM_READ;
    call.handle = handle;
    call.bufferLength = (size_t)count;
    call.buffer = malloc(call.bufferLength);
    if (call.buffer == NULL) cx_text_overflow();
    root = cx_gc_add_root(&array, (cx_uint)sizeof(array));
    cx_filestream_call_path(&call, path);
    if (!cx_filestream_run(&call, path, &durableErrorPath)) {
        cx_gc_remove_root(root);
        free(call.buffer);
        cx_filestream_throw_error(durableErrorPath, call.operation,
            call.nativeErrorCode, call.isMissingDirectory,
            call.isPathTooLong);
    }
    if (call.readCount != 0)
        memcpy((cx_byte *)array->_data + offset, call.buffer, call.readCount);
    cx_gc_remove_root(root);
    free(call.buffer);
    return (cx_int)call.readCount;
}

cx_int cxcore_System_IO_FileStream_ReadNative(
    cx_ptr handle, cx_string *path, cx_array *buffer, cx_uint offset, cx_uint count) {
    return cx_filestream_read(handle, path, buffer, offset, count);
}

void cxcore_System_IO_FileStream_WriteNative(
    cx_ptr handle, cx_string *path, cx_array *array, cx_uint offset, cx_uint count) {
    cx_filestream_call call = { 0 };
    cx_string *durableErrorPath;
    if (count == 0) return;
    call.operation = CX_FILESTREAM_WRITE;
    call.handle = handle;
    cx_filestream_call_path(&call, path);
    call.bufferLength = (size_t)count;
    call.buffer = malloc(call.bufferLength);
    if (call.buffer == NULL) cx_text_overflow();
    {
        struct cx_gc_root_handle *root = cx_gc_add_root(
            &array, (cx_uint)sizeof(array));
        memcpy(call.buffer, (const cx_byte *)array->_data + offset, call.bufferLength);
        cx_gc_remove_root(root);
    }
    if (!cx_filestream_run(&call, path, &durableErrorPath)) {
        free(call.buffer);
        cx_filestream_throw_error(durableErrorPath, call.operation,
            call.nativeErrorCode, call.isMissingDirectory,
            call.isPathTooLong);
    }
    free(call.buffer);
}

cx_int cxcore_System_IO_FileStream_ReadByteNative(cx_ptr handle, cx_string *path) {
    cx_filestream_call call = { 0 };
    cx_byte value = 0;
    call.operation = CX_FILESTREAM_READ;
    call.handle = handle;
    call.buffer = &value;
    call.bufferLength = 1u;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
    return call.readCount == 0 ? -1 : (cx_int)value;
}

void cxcore_System_IO_FileStream_WriteByteNative(
    cx_ptr handle, cx_byte value, cx_string *path) {
    cx_filestream_call call = { 0 };
    call.operation = CX_FILESTREAM_WRITE;
    call.handle = handle;
    call.buffer = &value;
    call.bufferLength = 1u;
    cx_filestream_call_path(&call, path);
    cx_filestream_run_or_throw(&call, path);
}
