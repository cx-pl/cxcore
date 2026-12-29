#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <windows.h>
#include <aclapi.h>
typedef HANDLE stream_test_thread;
typedef volatile LONG stream_test_flag;
static void stream_test_flag_set(stream_test_flag *flag) {
    InterlockedExchange(flag, 1);
}
static int stream_test_flag_get(stream_test_flag *flag) {
    return InterlockedCompareExchange(flag, 0, 0) != 0;
}
static void stream_test_yield(void) { Sleep(0); }
#else
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
typedef pthread_t stream_test_thread;
typedef _Atomic int stream_test_flag;
static void stream_test_flag_set(stream_test_flag *flag) {
    atomic_store_explicit(flag, 1, memory_order_release);
}
static int stream_test_flag_get(stream_test_flag *flag) {
    return atomic_load_explicit(flag, memory_order_acquire) != 0;
}
static void stream_test_yield(void) { sched_yield(); }
#endif
#include "cxcore.h"
#include "cxruntime.h"
#include "../platform/common/cxio.internal.h"

extern void cxcore_System_String___constructor__2(
    struct cxcore_System_String *value, cx_uint length, cx_ptr data);

typedef void (*stream_test_hook)(void *context);
extern void cx_memory_test_set_blocking_callback_hook(
    stream_test_hook hook, void *context);
extern size_t cx_memory_test_collection_count_get(void);

#if defined(_WIN32)
static wchar_t *copy_wide_string_for_windows_api(
    const struct cxcore_System_WideString *value) {
    cx_uint length = cxcore_System_WideString_Length___const_get(value);
    wchar_t *copy;
    if ((size_t)length > SIZE_MAX / sizeof(*copy) - 1u ||
        (length != 0u && value->_data == NULL)) {
        return NULL;
    }
    copy = (wchar_t *)malloc(((size_t)length + 1u) * sizeof(*copy));
    if (copy == NULL) return NULL;
    if (length != 0u) {
        memcpy(copy, value->_data, (size_t)length * sizeof(*copy));
    }
    copy[length] = L'\0';
    return copy;
}
#endif

typedef struct blocking_io_context {
    stream_test_flag entered;
    stream_test_flag collected;
} blocking_io_context;

static void block_io_callback_for_collection(void *state) {
    blocking_io_context *context = (blocking_io_context *)state;
    stream_test_flag_set(&context->entered);
    while (!stream_test_flag_get(&context->collected)) stream_test_yield();
}

#if defined(_WIN32)
static DWORD WINAPI blocking_io_collector(LPVOID state) {
#else
static void *blocking_io_collector(void *state) {
#endif
    blocking_io_context *context = (blocking_io_context *)state;
    cx_gc_attach_thread();
    while (!stream_test_flag_get(&context->entered)) stream_test_yield();
    cx_gc_collect();
    stream_test_flag_set(&context->collected);
    cx_gc_detach_thread();
#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static int start_blocking_io_collector(
    stream_test_thread *thread, blocking_io_context *context) {
#if defined(_WIN32)
    *thread = CreateThread(NULL, 0, blocking_io_collector, context, 0, NULL);
    return *thread != NULL;
#else
    return pthread_create(thread, NULL, blocking_io_collector, context) == 0;
#endif
}

static int join_blocking_io_collector(stream_test_thread thread) {
#if defined(_WIN32)
    DWORD result = WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    return result == WAIT_OBJECT_0;
#else
    return pthread_join(thread, NULL) == 0;
#endif
}

static int run_with_blocking_gc_collection(
    void (*action)(void *), void *actionState) {
    blocking_io_context context = {0};
    stream_test_thread thread;
    size_t collectionsBefore = cx_memory_test_collection_count_get();
    if (!start_blocking_io_collector(&thread, &context)) return 0;
    cx_memory_test_set_blocking_callback_hook(
        block_io_callback_for_collection, &context);
    action(actionState);
    cx_memory_test_set_blocking_callback_hook(NULL, NULL);
    if (!join_blocking_io_collector(thread)) return 0;
    return stream_test_flag_get(&context.collected) &&
        cx_memory_test_collection_count_get() > collectionsBefore;
}

typedef struct stream_failure_context {
    struct cxcore_System_IO_FileStream *stream;
    struct cxcore_System_Collections_Array *buffer;
    struct cxcore_System_String *path;
    uint32_t count;
} stream_failure_context;

typedef struct open_file_context {
    struct cxcore_System_String *path;
} open_file_context;

typedef struct file_open_options_context {
    struct cxcore_System_String *path;
    cxcore_System_IO_FileMode mode;
    cxcore_System_IO_FileAccess access;
    cxcore_System_IO_FileShare share;
} file_open_options_context;

static void fail_by_opening_for_read(void *state) {
    open_file_context *context = (open_file_context *)state;
    (void)cxcore_System_IO_File_Open__2(context->path,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_Read);
}

static void fail_by_opening_with_options(void *state) {
    file_open_options_context *context = (file_open_options_context *)state;
    (void)cxcore_System_IO_File_Open__3(context->path, context->mode,
        context->access, context->share);
}

static void expect_exception_type(void (*action)(void *), void *state,
    const struct cxcore_System_Reflection_TypeInfo *expectedType) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected a typed file-open exception");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        cx_exception_pop(&frame);
        if (CX_GET_TYPEINFO(error).Hash != expectedType->Hash) {
            const struct cxcore_System_String *actualName =
                CX_GET_TYPEINFO(error).Name;
            fprintf(stderr, "Expected exception hash %llu, received %.*s (%llu).\n",
                (unsigned long long)expectedType->Hash,
                actualName == NULL ? 0 : (int)actualName->_length,
                actualName == NULL ? "" : (const char *)actualName->_data,
                (unsigned long long)CX_GET_TYPEINFO(error).Hash);
        }
        assert(CX_GET_TYPEINFO(error).Hash == expectedType->Hash);
        cx_exception_clear();
    }
}

static void expect_io_exception_metadata(
    void (*action)(void *), void *state,
    const struct cxcore_System_Reflection_TypeInfo *expectedType,
    const struct cxcore_System_String *expectedPath,
    const char *expectedOperation) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected an I/O exception");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        const struct cxcore_System_IO_IOException *ioError =
            (const struct cxcore_System_IO_IOException *)error;
        const struct cxcore_System_String *actualPath;
        const struct cxcore_System_String *operation;
        const struct cxcore_System_String *domain;
        struct cxcore_System_Nullable nullablePath;
        struct cxcore_System_Nullable nullableOperation;
        struct cxcore_System_Nullable nullableDomain;
        size_t operationLength = strlen(expectedOperation);
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash == expectedType->Hash);
        nullablePath = cxcore_System_IO_IOException_Path___const_get(ioError);
        nullableOperation = cxcore_System_IO_IOException_Operation___const_get(ioError);
        nullableDomain = cxcore_System_IO_IOException_NativeErrorDomain___const_get(ioError);
        actualPath = (const struct cxcore_System_String *)
            cxcore_System_Nullable_GetValueChecked(&nullablePath, __FILE__, __LINE__);
        operation = (const struct cxcore_System_String *)
            cxcore_System_Nullable_GetValueChecked(&nullableOperation, __FILE__, __LINE__);
        domain = (const struct cxcore_System_String *)
            cxcore_System_Nullable_GetValueChecked(&nullableDomain, __FILE__, __LINE__);
        assert(actualPath != CX_NULL && expectedPath != CX_NULL);
        assert(actualPath->_length == expectedPath->_length);
        assert(memcmp(actualPath->_data, expectedPath->_data,
            expectedPath->_length) == 0);
        assert(operation != CX_NULL && operation->_length == operationLength);
        assert(memcmp(operation->_data, expectedOperation, operationLength) == 0);
#if defined(_WIN32)
        assert(domain != CX_NULL && domain->_length == 5u &&
            memcmp(domain->_data, "win32", 5u) == 0);
#else
        assert(domain != CX_NULL && domain->_length == 5u &&
            memcmp(domain->_data, "errno", 5u) == 0);
#endif
        assert(cxcore_System_IO_IOException_NativeErrorCode___const_get(ioError) != 0);
        cx_exception_clear();
    }
}

#if defined(_WIN32)
static int catches_exception_type(void (*action)(void *), void *state,
    const struct cxcore_System_Reflection_TypeInfo *expectedType) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        return 0;
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        int matches = CX_GET_TYPEINFO(error).Hash == expectedType->Hash;
        cx_exception_pop(&frame);
        cx_exception_clear();
        return matches;
    }
}
#endif

#if defined(_WIN32)
static int expect_windows_acl_denial(
    struct cxcore_System_String *path,
    const struct cxcore_System_Reflection_TypeInfo *expectedType) {
    struct cxcore_System_WideString *widePath =
        cxcore_System_String_ToWideString(path);
    wchar_t *nativePath = copy_wide_string_for_windows_api(widePath);
    HANDLE token = NULL;
    BYTE *tokenBuffer = NULL;
    DWORD tokenBytes = 0;
    PACL originalDacl = NULL;
    PACL deniedDacl = NULL;
    PSECURITY_DESCRIPTOR securityDescriptor = NULL;
    EXPLICIT_ACCESS_W denial;
    DWORD result;
    DWORD skipError = ERROR_SUCCESS;
    int updated = 0;
    int exercised = 0;
    int matched = 0;

    if (nativePath == NULL) {
        skipError = ERROR_NOT_ENOUGH_MEMORY;
        goto cleanup;
    }

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        skipError = GetLastError();
        goto cleanup;
    }
    (void)GetTokenInformation(token, TokenUser, NULL, 0, &tokenBytes);
    skipError = GetLastError();
    if (skipError != ERROR_INSUFFICIENT_BUFFER || tokenBytes == 0) goto cleanup;
    tokenBuffer = (BYTE *)malloc(tokenBytes);
    if (tokenBuffer == NULL) {
        skipError = ERROR_NOT_ENOUGH_MEMORY;
        goto cleanup;
    }
    if (!GetTokenInformation(token, TokenUser, tokenBuffer, tokenBytes,
            &tokenBytes)) {
        skipError = GetLastError();
        goto cleanup;
    }
    result = GetNamedSecurityInfoW(nativePath, SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION, NULL, NULL, &originalDacl, NULL,
        &securityDescriptor);
    if (result != ERROR_SUCCESS) {
        skipError = result;
        goto cleanup;
    }

    memset(&denial, 0, sizeof(denial));
    denial.grfAccessPermissions = FILE_GENERIC_READ;
    denial.grfAccessMode = DENY_ACCESS;
    denial.grfInheritance = NO_INHERITANCE;
    BuildTrusteeWithSidW(&denial.Trustee,
        ((TOKEN_USER *)tokenBuffer)->User.Sid);
    result = SetEntriesInAclW(1u, &denial, originalDacl, &deniedDacl);
    if (result != ERROR_SUCCESS) {
        skipError = result;
        goto cleanup;
    }
    result = SetNamedSecurityInfoW(nativePath, SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION, NULL, NULL, deniedDacl, NULL);
    if (result != ERROR_SUCCESS) {
        skipError = result;
        goto cleanup;
    }
    updated = 1;
    {
        open_file_context deniedOpen = {.path = path};
        exercised = 1;
        matched = catches_exception_type(fail_by_opening_for_read,
            &deniedOpen, expectedType);
    }

cleanup:
    if (updated) {
        result = SetNamedSecurityInfoW(nativePath, SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION, NULL, NULL, originalDacl, NULL);
        assert(result == ERROR_SUCCESS);
    }
    if (!exercised) {
        fprintf(stderr, "SKIP Windows ACL enforcement probe (error %lu).\n",
            (unsigned long)skipError);
    }
    if (deniedDacl != NULL) LocalFree(deniedDacl);
    if (securityDescriptor != NULL) LocalFree(securityDescriptor);
    free(nativePath);
    free(tokenBuffer);
    if (token != NULL) CloseHandle(token);
    if (exercised) assert(matched && "Windows ACL denial returned wrong result");
    return matched;
}
#endif

static void fail_by_writing(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    cxcore_System_IO_FileStream_Write(context->stream, context->buffer, 0u,
        context->count);
}

static void fail_by_flushing(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    cxcore_System_IO_FileStream_Flush(context->stream);
}

static void fail_by_disposing(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    cxcore_System_IO_FileStream_Dispose(context->stream);
}

static void fail_after_opening(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    (void)cxcore_System_IO_File_Open__2(context->path,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_ReadWrite);
}

static void expect_io_failure(void (*action)(void *), void *state) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected an I/O exception");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash ==
            cxcore_System_IO_IOException___typeinfo.Hash);
        assert(cxcore_System_IO_IOException_NativeErrorCode___const_get(
            (const struct cxcore_System_IO_IOException *)error) != 0);
        cx_exception_clear();
    }
}

static void fail_by_reading(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    (void)cxcore_System_IO_FileStream_ReadByte(context->stream);
}

static void read_stream_range(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    (void)cxcore_System_IO_FileStream_Read(context->stream, context->buffer,
        0u, context->count);
}

static void expect_object_disposed(void (*action)(void *), void *state) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected ObjectDisposedException");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash ==
            cxcore_System_ObjectDisposedException___typeinfo.Hash);
        cx_exception_clear();
    }
}

typedef struct shrink_read_context {
#if defined(_WIN32)
    HANDLE file;
#else
    int file;
#endif
    int changed;
} shrink_read_context;

static void shrink_open_file_before_read(void *state) {
    shrink_read_context *context = (shrink_read_context *)state;
    if (context->changed) return;
    context->changed = 1;
#if defined(_WIN32)
    LARGE_INTEGER length;
    length.QuadPart = 2;
    assert(SetFilePointerEx(context->file, length, NULL, FILE_BEGIN));
    assert(SetEndOfFile(context->file));
#else
    assert(ftruncate(context->file, 2) == 0);
#endif
}

static void grow_open_file_before_read(void *state) {
    shrink_read_context *context = (shrink_read_context *)state;
    if (context->changed) return;
    context->changed = 1;
#if defined(_WIN32)
    static const BYTE suffix[] = {36u, 48u};
    LARGE_INTEGER end;
    DWORD written = 0;
    end.QuadPart = 0;
    assert(SetFilePointerEx(context->file, end, NULL, FILE_END));
    assert(WriteFile(context->file, suffix, (DWORD)sizeof(suffix),
        &written, NULL));
    assert(written == (DWORD)sizeof(suffix));
#else
    static const unsigned char suffix[] = {36u, 48u};
    assert(lseek(context->file, 0, SEEK_END) >= 0);
    assert(write(context->file, suffix, sizeof(suffix)) ==
        (ssize_t)sizeof(suffix));
#endif
}

static void read_exactly(void *state) {
    stream_failure_context *context = (stream_failure_context *)state;
    cxcore_System_IO_Stream_ReadExactly(
        (struct cxcore_System_IO_Stream *)context->stream,
        context->buffer, 0u, context->count);
}

static void expect_end_of_stream(void (*action)(void *), void *state) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected EndOfStreamException");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash ==
            cxcore_System_IO_EndOfStreamException___typeinfo.Hash);
        cx_exception_clear();
    }
}

int main(void) {
    struct cxcore_System_String *path = cxcore_System_IO_Path_GetTempFileName();
    struct cxcore_System_String *newPath = cxcore_System_IO_Path_GetTempFileName();
    struct cxcore_System_String *missingLeaf =
        cxcore_System_IO_Path_GetTempFileName();
    struct cxcore_System_String *missingParent =
        cxcore_System_IO_Path_GetTempFileName();
    struct cxcore_System_Collections_Array *source;
    struct cxcore_System_Collections_Array *destination;
    struct cxcore_System_IO_FileStream *stream;
    cx_byte *sourceBytes;
    cx_byte *destinationBytes;

    cxcore_System_IO_File_Delete(path);
    cxcore_System_IO_File_Delete(newPath);
    cxcore_System_IO_File_Delete(missingLeaf);
    cxcore_System_IO_File_Delete(missingParent);
    open_file_context missingLeafOpen = {.path = missingLeaf};
    expect_exception_type(fail_by_opening_for_read, &missingLeafOpen,
        &cxcore_System_IO_FileNotFoundException___typeinfo);
    struct cxcore_System_String *missingChild = cxcore_System_IO_Path_Combine(
        missingParent, cxcore_System_IO_Path_GetFileName(missingLeaf));
    open_file_context missingParentOpen = {.path = missingChild};
    expect_exception_type(fail_by_opening_for_read, &missingParentOpen,
        &cxcore_System_IO_DirectoryNotFoundException___typeinfo);
    {
        cx_byte *componentBytes = (cx_byte *)cxcore_System_Memory_Alloc(300u);
        struct cxcore_System_String *component =
            (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(*component));
        struct cxcore_System_String *tooLongPath;
        open_file_context tooLongOpen;
        memset(componentBytes, 'a', 300u);
        cxcore_System_String___constructor__2(component, 300u, componentBytes);
        tooLongPath = cxcore_System_IO_Path_Combine(
            cxcore_System_IO_Path_GetTempPath(), component);
        tooLongOpen.path = tooLongPath;
        expect_io_exception_metadata(fail_by_opening_for_read, &tooLongOpen,
            &cxcore_System_IO_PathTooLongException___typeinfo, tooLongPath,
            "FileStream.Open");
    }
#if !defined(_WIN32)
    {
        file_open_options_context unsupportedShare = {
            .path = path,
            .mode = cxcore_System_IO_FileMode_Open,
            .access = cxcore_System_IO_FileAccess_Read,
            .share = cxcore_System_IO_FileShare_Write
        };
        expect_exception_type(fail_by_opening_with_options, &unsupportedShare,
            &cxcore_System_NotSupportedException___typeinfo);
    }
#endif
    {
        file_open_options_context invalidMode = {
            .path = path,
            .mode = (cxcore_System_IO_FileMode)99,
            .access = cxcore_System_IO_FileAccess_Read,
            .share = cxcore_System_IO_FileShare_None
        };
        file_open_options_context invalidAccess = {
            .path = path,
            .mode = cxcore_System_IO_FileMode_Open,
            .access = (cxcore_System_IO_FileAccess)99,
            .share = cxcore_System_IO_FileShare_None
        };
        file_open_options_context invalidShare = {
            .path = path,
            .mode = cxcore_System_IO_FileMode_Open,
            .access = cxcore_System_IO_FileAccess_Read,
            .share = (cxcore_System_IO_FileShare)8
        };
        file_open_options_context readOnlyCreate = {
            .path = path,
            .mode = cxcore_System_IO_FileMode_Create,
            .access = cxcore_System_IO_FileAccess_Read,
            .share = cxcore_System_IO_FileShare_None
        };
        file_open_options_context appendRead = {
            .path = path,
            .mode = cxcore_System_IO_FileMode_Append,
            .access = cxcore_System_IO_FileAccess_Read,
            .share = cxcore_System_IO_FileShare_None
        };
        expect_exception_type(fail_by_opening_with_options, &invalidMode,
            &cxcore_System_ArgumentOutOfRangeException___typeinfo);
        expect_exception_type(fail_by_opening_with_options, &invalidAccess,
            &cxcore_System_ArgumentOutOfRangeException___typeinfo);
        expect_exception_type(fail_by_opening_with_options, &invalidShare,
            &cxcore_System_ArgumentOutOfRangeException___typeinfo);
        expect_exception_type(fail_by_opening_with_options, &readOnlyCreate,
            &cxcore_System_ArgumentException___typeinfo);
        expect_exception_type(fail_by_opening_with_options, &appendRead,
            &cxcore_System_ArgumentException___typeinfo);
    }

    stream = cxcore_System_IO_File_Create(path);
    source = cx_array_new(4u, (cx_uint)sizeof(cx_byte));
    sourceBytes = (cx_byte *)source->_data;
    sourceBytes[0] = 12u;
    sourceBytes[1] = 24u;
    sourceBytes[2] = 36u;
    sourceBytes[3] = 48u;
    file_open_options_context sharingConflict = {
        .path = path,
        .mode = cxcore_System_IO_FileMode_Open,
        .access = cxcore_System_IO_FileAccess_Read,
        .share = cxcore_System_IO_FileShare_None
    };
    expect_io_exception_metadata(fail_by_opening_with_options,
        &sharingConflict, &cxcore_System_IO_IOException___typeinfo,
        path, "FileStream.Open");
    stream_failure_context gcWrite = {
        .stream = stream, .buffer = source, .path = path, .count = 4u
    };
    assert(run_with_blocking_gc_collection(fail_by_writing, &gcWrite));
    assert(cxcore_System_IO_FileStream_Length___get(stream) == 4);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == 4);
    destination = cx_array_new(2u, (cx_uint)sizeof(cx_byte));
    assert(cxcore_System_IO_FileStream_Seek(
        stream, 1, cxcore_System_IO_SeekOrigin_Begin) == 1);
    stream_failure_context gcRead = {
        .stream = stream, .buffer = destination, .path = path, .count = 2u
    };
    assert(run_with_blocking_gc_collection(read_stream_range, &gcRead));
    destinationBytes = (cx_byte *)destination->_data;
    assert(destinationBytes[0] == 24u);
    assert(destinationBytes[1] == 36u);
    cxcore_System_IO_FileStream_SetLength(stream, 2);
    assert(cxcore_System_IO_FileStream_Length___get(stream) == 2);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == 2);
    cxcore_System_IO_FileStream_Flush(stream);
    cxcore_System_IO_FileStream_Dispose(stream);

    /* Injected access denial exercises the typed open-error mapping. */
    open_file_context deniedOpen = {.path = path};
    cx_io_test_inject_file_stream_failure(
        CX_IO_TEST_FILE_STREAM_ACCESS_DENIED, 0u);
    expect_exception_type(fail_by_opening_for_read, &deniedOpen,
        &cxcore_System_UnauthorizedAccessException___typeinfo);
#if defined(_WIN32)
    (void)expect_windows_acl_denial(path,
        &cxcore_System_UnauthorizedAccessException___typeinfo);
#endif
#if !defined(_WIN32)
    /* Exercise the host filesystem's permission denial, not only injection. */
    if (geteuid() != 0) {
        char *nativePath = (char *)malloc((size_t)path->_length + 1u);
        assert(nativePath != NULL);
        memcpy(nativePath, path->_data, path->_length);
        nativePath[path->_length] = '\0';
        assert(chmod(nativePath, 0) == 0);
        expect_exception_type(fail_by_opening_for_read, &deniedOpen,
            &cxcore_System_UnauthorizedAccessException___typeinfo);
        assert(chmod(nativePath, S_IRUSR | S_IWUSR) == 0);
        free(nativePath);
    }
#endif

    stream = cxcore_System_IO_File_OpenRead(path);
    assert(cxcore_System_IO_FileStream_CanRead___get(stream) == CX_TRUE);
    assert(cxcore_System_IO_FileStream_CanWrite___get(stream) == CX_FALSE);
    assert(cxcore_System_IO_FileStream_ReadByte(stream) == 12);
    cxcore_System_IO_FileStream_Dispose(stream);
    cxcore_System_IO_FileStream_Dispose(stream);
    assert(cxcore_System_IO_FileStream_CanRead___get(stream) == CX_FALSE);
    assert(cxcore_System_IO_FileStream_CanWrite___get(stream) == CX_FALSE);
    assert(cxcore_System_IO_FileStream_CanSeek___get(stream) == CX_FALSE);
    stream_failure_context disposed = {
        .stream = stream, .buffer = source, .path = path, .count = 1u
    };
    expect_object_disposed(fail_by_reading, &disposed);

    stream = cxcore_System_IO_File_OpenWrite(path);
    cxcore_System_IO_FileStream_Dispose(stream);
    disposed.stream = stream;
    expect_object_disposed(fail_by_writing, &disposed);

    stream = cxcore_System_IO_File_OpenWrite(path);
    cxcore_System_IO_FileStream_WriteByte(stream, 99u);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == 1);
    cxcore_System_IO_FileStream_Dispose(stream);

    stream = cxcore_System_IO_File_Open__2(
        path, cxcore_System_IO_FileMode_Append,
        cxcore_System_IO_FileAccess_Write);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == 2);
    cxcore_System_IO_FileStream_WriteByte(stream, 77u);
    assert(cxcore_System_IO_FileStream_Length___get(stream) == 3);
    cxcore_System_IO_FileStream_Dispose(stream);

    stream = cxcore_System_IO_File_Open__2(
        path, cxcore_System_IO_FileMode_Truncate,
        cxcore_System_IO_FileAccess_Write);
    assert(cxcore_System_IO_FileStream_Length___get(stream) == 0);
    cxcore_System_IO_FileStream_Dispose(stream);

    stream = cxcore_System_IO_File_Open__2(
        newPath, cxcore_System_IO_FileMode_CreateNew,
        cxcore_System_IO_FileAccess_Write);
    cxcore_System_IO_FileStream_WriteByte(stream, 55u);
    cxcore_System_IO_FileStream_Dispose(stream);
    assert(cxcore_System_IO_File_Exists(newPath) == CX_TRUE);
    cxcore_System_IO_File_Delete(newPath);
    assert(cxcore_System_IO_File_Exists(path) == CX_TRUE);

    /* Inject a short read and an interrupted system call deterministically. */
    stream = cxcore_System_IO_File_Create(path);
    cxcore_System_IO_FileStream_Write(stream, source, 0u, 4u);
    cxcore_System_IO_FileStream_Dispose(stream);
    stream = cxcore_System_IO_File_OpenRead(path);
    destination = cx_array_new(4u, (cx_uint)sizeof(cx_byte));
    cx_io_test_inject_file_stream_failure(
        CX_IO_TEST_FILE_STREAM_SHORT_READ, 2u);
    assert(cxcore_System_IO_FileStream_Read(stream, destination, 0u, 4u) == 2);
#if !defined(_WIN32)
    assert(cxcore_System_IO_FileStream_Seek(
        stream, 0, cxcore_System_IO_SeekOrigin_Begin) == 0);
    cx_io_test_inject_file_stream_failure(
        CX_IO_TEST_FILE_STREAM_INTERRUPTED, 0u);
    assert(cxcore_System_IO_FileStream_Read(stream, destination, 0u, 4u) == 4);
#endif
    cxcore_System_IO_FileStream_Dispose(stream);

    /* ReadExactly reports EOF if an open file shrinks during the transfer. */
    stream = cxcore_System_IO_File_Create(path);
    cxcore_System_IO_FileStream_Write(stream, source, 0u, 4u);
    cxcore_System_IO_FileStream_Dispose(stream);
    stream = cxcore_System_IO_File_Open__3(path,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_Read,
#if defined(_WIN32)
        (cxcore_System_IO_FileShare)(cxcore_System_IO_FileShare_Read |
            cxcore_System_IO_FileShare_Write));
#else
        cxcore_System_IO_FileShare_None);
#endif
    destination = cx_array_new(4u, (cx_uint)sizeof(cx_byte));
    stream_failure_context shrinkingRead = {
        .stream = stream, .buffer = destination, .path = path, .count = 4u
    };
    shrink_read_context shrinkContext = {0};
#if defined(_WIN32)
    struct cxcore_System_WideString *widePath =
        cxcore_System_String_ToWideString(path);
    wchar_t *nativePath = copy_wide_string_for_windows_api(widePath);
    assert(nativePath != NULL);
    shrinkContext.file = CreateFileW(nativePath, GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    free(nativePath);
    assert(shrinkContext.file != INVALID_HANDLE_VALUE);
#else
    char *nativePath = (char *)malloc((size_t)path->_length + 1u);
    assert(nativePath != NULL);
    memcpy(nativePath, path->_data, path->_length);
    nativePath[path->_length] = '\0';
    shrinkContext.file = open(nativePath, O_WRONLY);
    free(nativePath);
    assert(shrinkContext.file >= 0);
#endif
    cx_memory_test_set_blocking_callback_hook(
        shrink_open_file_before_read, &shrinkContext);
    expect_end_of_stream(read_exactly, &shrinkingRead);
    cx_memory_test_set_blocking_callback_hook(NULL, NULL);
#if defined(_WIN32)
    assert(CloseHandle(shrinkContext.file));
#else
    assert(close(shrinkContext.file) == 0);
#endif
    cxcore_System_IO_FileStream_Dispose(stream);

    /* ReadExactly can complete when an open file grows before its read. */
    stream = cxcore_System_IO_File_Create(path);
    cxcore_System_IO_FileStream_Write(stream, source, 0u, 2u);
    cxcore_System_IO_FileStream_Dispose(stream);
    stream = cxcore_System_IO_File_Open__3(path,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_Read,
#if defined(_WIN32)
        (cxcore_System_IO_FileShare)(cxcore_System_IO_FileShare_Read |
            cxcore_System_IO_FileShare_Write));
#else
        cxcore_System_IO_FileShare_None);
#endif
    destination = cx_array_new(4u, (cx_uint)sizeof(cx_byte));
    stream_failure_context growingRead = {
        .stream = stream, .buffer = destination, .path = path, .count = 4u
    };
    shrink_read_context growthContext = {0};
#if defined(_WIN32)
    widePath = cxcore_System_String_ToWideString(path);
    nativePath = copy_wide_string_for_windows_api(widePath);
    assert(nativePath != NULL);
    growthContext.file = CreateFileW(nativePath, GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    free(nativePath);
    assert(growthContext.file != INVALID_HANDLE_VALUE);
#else
    nativePath = (char *)malloc((size_t)path->_length + 1u);
    assert(nativePath != NULL);
    memcpy(nativePath, path->_data, path->_length);
    nativePath[path->_length] = '\0';
    growthContext.file = open(nativePath, O_WRONLY);
    free(nativePath);
    assert(growthContext.file >= 0);
#endif
    cx_memory_test_set_blocking_callback_hook(
        grow_open_file_before_read, &growthContext);
    read_exactly(&growingRead);
    cx_memory_test_set_blocking_callback_hook(NULL, NULL);
#if defined(_WIN32)
    assert(CloseHandle(growthContext.file));
#else
    assert(close(growthContext.file) == 0);
#endif
    destinationBytes = (cx_byte *)destination->_data;
    assert(destinationBytes[0] == 12u && destinationBytes[1] == 24u &&
        destinationBytes[2] == 36u && destinationBytes[3] == 48u);
    cxcore_System_IO_FileStream_Dispose(stream);

    /* A successful short native write is retried until the whole range lands. */
    stream = cxcore_System_IO_File_Create(newPath);
    cx_io_test_inject_file_stream_failure(
        CX_IO_TEST_FILE_STREAM_SHORT_WRITE, 2u);
    cxcore_System_IO_FileStream_Write(stream, source, 0u, 4u);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == 4);
    cxcore_System_IO_FileStream_Dispose(stream);
    stream = cxcore_System_IO_File_OpenRead(newPath);
    destination = cx_array_new(4u, (cx_uint)sizeof(cx_byte));
    assert(cxcore_System_IO_FileStream_Read(stream, destination, 0u, 4u) == 4);
    destinationBytes = (cx_byte *)destination->_data;
    assert(destinationBytes[0] == 12u && destinationBytes[1] == 24u &&
        destinationBytes[2] == 36u && destinationBytes[3] == 48u);
    cxcore_System_IO_FileStream_Dispose(stream);

    /* Partial progress is retained when the next native write reports ENOSPC. */
    stream = cxcore_System_IO_File_Create(newPath);
    stream_failure_context failure = {
        .stream = stream, .buffer = source, .path = newPath, .count = 4u
    };
    cx_io_test_inject_file_stream_failure(
        CX_IO_TEST_FILE_STREAM_DISK_FULL_AFTER_WRITE, 2u);
    expect_io_failure(fail_by_writing, &failure);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == 2);
    cxcore_System_IO_FileStream_Dispose(stream);

    /* Flush and close failures surface after their native cleanup runs. */
    stream = cxcore_System_IO_File_Open__2(newPath,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_ReadWrite);
    failure.stream = stream;
    cx_io_test_inject_file_stream_failure(CX_IO_TEST_FILE_STREAM_FLUSH_FAIL, 0u);
    expect_io_failure(fail_by_flushing, &failure);
    cx_io_test_inject_file_stream_failure(CX_IO_TEST_FILE_STREAM_CLOSE_FAIL, 0u);
    expect_io_failure(fail_by_disposing, &failure);
    stream = cxcore_System_IO_File_Open__2(newPath,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_ReadWrite);
    cxcore_System_IO_FileStream_Dispose(stream);

    /* Failed construction closes the handle acquired before the injected fault. */
    cx_io_test_inject_file_stream_failure(
        CX_IO_TEST_FILE_STREAM_OPEN_FAIL_AFTER_ACQUIRE, 0u);
    expect_io_failure(fail_after_opening, &failure);
    stream = cxcore_System_IO_File_Open__2(newPath,
        cxcore_System_IO_FileMode_Open, cxcore_System_IO_FileAccess_ReadWrite);
    cxcore_System_IO_FileStream_Dispose(stream);

    /* A sparse file checks 64-bit offsets without a multi-gigabyte allocation. */
    stream = cxcore_System_IO_File_Create(newPath);
    const int64_t sparseLength = INT64_C(4294967313);
    cxcore_System_IO_FileStream_SetLength(stream, sparseLength);
    assert(cxcore_System_IO_FileStream_Length___get(stream) == sparseLength);
    assert(cxcore_System_IO_FileStream_Seek(stream, sparseLength - 1,
        cxcore_System_IO_SeekOrigin_Begin) == sparseLength - 1);
    cxcore_System_IO_FileStream_WriteByte(stream, 0x5Au);
    assert(cxcore_System_IO_FileStream_Position___get(stream) == sparseLength);
    cxcore_System_IO_FileStream_Seek(stream, sparseLength - 1,
        cxcore_System_IO_SeekOrigin_Begin);
    assert(cxcore_System_IO_FileStream_ReadByte(stream) == 0x5A);
    cxcore_System_IO_FileStream_Dispose(stream);
    struct cxcore_System_IO_FileInfo *sparseInfo =
        cxcore_System_Memory_Alloc((cx_uint)sizeof(*sparseInfo));
    cxcore_System_IO_FileInfo___constructor(sparseInfo, newPath);
    assert(cxcore_System_IO_FileInfo_Length___get(sparseInfo) == sparseLength);

    cxcore_System_IO_File_Delete(path);
    cxcore_System_IO_File_Delete(newPath);
    return 0;
}
