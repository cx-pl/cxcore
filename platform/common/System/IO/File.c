#include "cxcore.h"
#include "../Text.internal.h"
#include "../../cxio.internal.h"
#include "../../../platform.h"
#include "../../../../include/cxruntime.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#if defined(CX_PLATFORM_WIN)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct cxcore_System_String cx_string;
void cxcore_System_IO_File_Copy__2(cx_string *source, cx_string *destination, cx_bool overwrite);

#if !defined(CX_USE_GENERATED_CORE)
extern void __cx_io_init_CXCORE(void);
#define CX_FILE_METADATA_INIT() __cx_io_init_CXCORE()
#else
#define CX_FILE_METADATA_INIT() ((void)0)
#endif

CX_STRING_DEF(cx_file_operation_exists, "File.Exists");
CX_STRING_DEF(cx_file_operation_delete, "File.Delete");
CX_STRING_DEF(cx_file_operation_copy, "File.Copy");
CX_STRING_DEF(cx_file_operation_move, "File.Move");
CX_STRING_DEF(cx_file_error_message, "The file operation failed.");
CX_STRING_DEF(cx_file_parameter_path, "path");
CX_STRING_DEF(cx_file_parameter_source, "source");
CX_STRING_DEF(cx_file_parameter_destination, "destination");
CX_STRING_DEF(cx_file_domain_win32, "win32");
CX_STRING_DEF(cx_file_domain_errno, "errno");
CX_STRING_DEF(cx_file_invalid_path, "Path values cannot contain embedded NUL characters.");

static CX_NORETURN void cx_file_invalid_value(const char *parameter) {
    const struct cxcore_System_String *name = &cx_file_parameter_path;
    struct cxcore_System_ArgumentException *error =
        cx_exception_allocate_durable(cxcore_System_ArgumentException___typeinfo.Size);
    if (strcmp(parameter, "source") == 0) name = &cx_file_parameter_source;
    else if (strcmp(parameter, "destination") == 0) name = &cx_file_parameter_destination;
    cxcore_System_ArgumentException___constructor__3(
        error, cx_nullable_wrap_payload((cx_ptr)&cx_file_invalid_path),
        cx_nullable_wrap_payload((cx_ptr)name));
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static void cx_file_validate(const cx_string *path, const char *parameter) {
    if (path == CX_NULL) cx_text_argument_null(parameter);
    if (path->_length != 0 && path->_data == CX_NULL) cx_text_argument_range(parameter);
    if (path->_length != 0 && memchr(path->_data, 0, path->_length) != NULL)
        cx_file_invalid_value(parameter);
}

static void *cx_file_native_path(const cx_string *path) {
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

static int cx_file_path_component_too_long(const cx_string *path) {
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

typedef struct cx_file_call {
    void *source;
    void *destination;
    int operation;
    int overwrite;
    int succeeded;
    int nativeErrorCode;
    int failedDestination;
    int isMissingDirectory;
} cx_file_call;

enum { CX_FILE_EXISTS, CX_FILE_DELETE, CX_FILE_COPY, CX_FILE_MOVE };

static void cx_file_native_call(void *state) {
    cx_file_call *call = (cx_file_call *)state;
    switch (call->operation) {
    case CX_FILE_EXISTS:
        call->succeeded = cx_platform_file_exists(call->source, &call->nativeErrorCode);
        break;
    case CX_FILE_DELETE:
        call->succeeded = cx_platform_file_delete(call->source, &call->nativeErrorCode);
        break;
    case CX_FILE_COPY:
        call->succeeded = cx_platform_file_copy(call->source, call->destination,
            call->overwrite, &call->nativeErrorCode, &call->failedDestination,
            &call->isMissingDirectory);
        break;
    default:
        call->succeeded = cx_platform_file_move(call->source, call->destination,
            &call->nativeErrorCode, &call->failedDestination,
            &call->isMissingDirectory);
        break;
    }
}

static CX_NORETURN void cx_file_throw_error(
    cx_string *durablePath, const struct cxcore_System_String *operation,
    int nativeErrorCode, int isMissingDirectory, int isPathTooLong) {
    const struct cxcore_System_String *domain =
#if defined(CX_PLATFORM_WIN)
        &cx_file_domain_win32;
#else
        &cx_file_domain_errno;
#endif
#if !defined(CX_PLATFORM_WIN)
    (void)isPathTooLong;
#endif
#if defined(CX_PLATFORM_WIN)
    (void)isMissingDirectory;
#endif
#if defined(CX_PLATFORM_WIN)
    if (nativeErrorCode == ERROR_FILENAME_EXCED_RANGE ||
        (isPathTooLong && (nativeErrorCode == ERROR_PATH_NOT_FOUND ||
            nativeErrorCode == ERROR_INVALID_NAME))) {
        struct cxcore_System_IO_PathTooLongException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_PathTooLongException___typeinfo.Size);
        cxcore_System_IO_PathTooLongException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
            durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_FILE_NOT_FOUND) {
        struct cxcore_System_IO_FileNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_FileNotFoundException___typeinfo.Size);
        cxcore_System_IO_FileNotFoundException___constructor__6(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operation),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ERROR_PATH_NOT_FOUND) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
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
            error, cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#else
    if (nativeErrorCode == ENOENT && !isMissingDirectory) {
        struct cxcore_System_IO_FileNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_FileNotFoundException___typeinfo.Size);
        cxcore_System_IO_FileNotFoundException___constructor__6(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
            cx_nullable_wrap_payload((cx_ptr)durablePath),
            cx_nullable_wrap_payload((cx_ptr)operation),
            cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == ENOTDIR || isMissingDirectory) {
        struct cxcore_System_IO_DirectoryNotFoundException *error =
            cx_exception_allocate_durable(
                cxcore_System_IO_DirectoryNotFoundException___typeinfo.Size);
        cxcore_System_IO_DirectoryNotFoundException___constructor__5(error,
            cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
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
            cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
            durablePath, operation, domain, nativeErrorCode);
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (nativeErrorCode == EACCES || nativeErrorCode == EPERM) {
        struct cxcore_System_UnauthorizedAccessException *error =
            cx_exception_allocate_durable(
                cxcore_System_UnauthorizedAccessException___typeinfo.Size);
        cxcore_System_UnauthorizedAccessException___constructor__2(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
#endif
    struct cxcore_System_IO_IOException *error =
        cx_exception_allocate_durable(cxcore_System_IO_IOException___typeinfo.Size);
    cxcore_System_IO_IOException___constructor__5(error,
        cx_nullable_wrap_payload((cx_ptr)&cx_file_error_message),
        cx_nullable_wrap_payload((cx_ptr)operation),
        cx_nullable_wrap_payload((cx_ptr)durablePath),
        cx_nullable_wrap_payload((cx_ptr)domain), nativeErrorCode);
    cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
}

static int cx_file_run(
    int operation, const cx_string *source, const cx_string *destination,
    int overwrite, const struct cxcore_System_String *operationName,
    int missingIsSuccess) {
    cx_file_call *call = (cx_file_call *)calloc(1, sizeof(*call));
    cx_string *sourceRoot = (cx_string *)source;
    cx_string *destinationRoot = (cx_string *)destination;
    struct cx_gc_root_handle *sourceRootHandle;
    struct cx_gc_root_handle *destinationRootHandle = NULL;
    int succeeded;
    int errorCode;
    int failedDestination;
    int isMissingDirectory;
    int isPathTooLong = 0;
    int missingIsSuccessful;
    cx_string *durableErrorPath = NULL;
    if (call == NULL) cx_text_overflow();
    sourceRootHandle = cx_gc_add_root(&sourceRoot, (cx_uint)sizeof(sourceRoot));
    if (destinationRoot != CX_NULL) {
        destinationRootHandle = cx_gc_add_root(
            &destinationRoot, (cx_uint)sizeof(destinationRoot));
    }
    call->operation = operation;
    call->overwrite = overwrite;
    call->source = cx_file_native_path(sourceRoot);
    if (destinationRoot != CX_NULL)
        call->destination = cx_file_native_path(destinationRoot);
    cx_gc_run_blocking(cx_file_native_call, call);
    free(call->source);
    free(call->destination);
    succeeded = call->succeeded;
    errorCode = call->nativeErrorCode;
    failedDestination = call->failedDestination;
    isMissingDirectory = call->isMissingDirectory;
    missingIsSuccessful = !succeeded && missingIsSuccess &&
#if defined(CX_PLATFORM_WIN)
        (errorCode == ERROR_FILE_NOT_FOUND || errorCode == ERROR_PATH_NOT_FOUND);
#else
        errorCode == ENOENT;
#endif
    if (!succeeded && !missingIsSuccessful && operation != CX_FILE_EXISTS) {
        cx_string *errorPath = failedDestination && destinationRoot != CX_NULL
            ? destinationRoot : sourceRoot;
        isPathTooLong = cx_file_path_component_too_long(errorPath);
        durableErrorPath = errorPath == CX_NULL ? CX_NULL
            : (cx_string *)cx_exception_copy_durable((cx_ptr)errorPath);
    }
    free(call);
    if (destinationRootHandle != NULL) cx_gc_remove_root(destinationRootHandle);
    cx_gc_remove_root(sourceRootHandle);
    if (missingIsSuccessful) return 1;
    if (!succeeded && operation != CX_FILE_EXISTS)
        cx_file_throw_error(durableErrorPath, operationName, errorCode,
            isMissingDirectory, isPathTooLong);
    return succeeded;
}

cx_bool cxcore_System_IO_File_Exists(cx_string *path) {
    CX_FILE_METADATA_INIT();
    if (path == CX_NULL || (path->_length != 0 &&
        (path->_data == CX_NULL || memchr(path->_data, 0, path->_length) != NULL)))
        return CX_FALSE;
    return cx_file_run(CX_FILE_EXISTS, path, CX_NULL, 0,
        &cx_file_operation_exists, 0) ? CX_TRUE : CX_FALSE;
}

void cxcore_System_IO_File_Delete(cx_string *path) {
    CX_FILE_METADATA_INIT();
    cx_file_validate(path, "path");
    (void)cx_file_run(CX_FILE_DELETE, path, CX_NULL, 0,
        &cx_file_operation_delete, 1);
}

void cxcore_System_IO_File_Copy(cx_string *source, cx_string *destination) {
    cxcore_System_IO_File_Copy__2(source, destination, CX_FALSE);
}

void cxcore_System_IO_File_Copy__2(
    cx_string *source, cx_string *destination, cx_bool overwrite) {
    CX_FILE_METADATA_INIT();
    cx_file_validate(source, "source");
    cx_file_validate(destination, "destination");
    (void)cx_file_run(CX_FILE_COPY, source, destination,
        overwrite == CX_TRUE, &cx_file_operation_copy, 0);
}

void cxcore_System_IO_File_Move(cx_string *source, cx_string *destination) {
    CX_FILE_METADATA_INIT();
    cx_file_validate(source, "source");
    cx_file_validate(destination, "destination");
    (void)cx_file_run(CX_FILE_MOVE, source, destination, 0,
        &cx_file_operation_move, 0);
}
