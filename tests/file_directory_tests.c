#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <wchar.h>
#else
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#endif
#include "cxcore.h"
#include "cxruntime.h"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#else
#include <unistd.h>
#endif

typedef struct cxcore_System_String cx_string;
extern void cxcore_System_String___constructor__2(
    cx_string *value, cx_uint length, cx_ptr data);
typedef struct cx_iface_ref (*cx_get_enumerator_fn)(cx_ptr instance);
typedef cx_bool (*cx_move_next_fn)(cx_ptr instance);
typedef void (*cx_dispose_fn)(cx_ptr instance);
typedef void (*cx_test_action)(void *state);
extern void cx_io_test_inject_directory_enumerator_errors(
    int moveErrorCode, int closeErrorCode);
extern int cx_io_test_directory_enumerator_errors_pending(void);

#if defined(_WIN32)
typedef HANDLE directory_test_thread;
typedef volatile LONG directory_test_counter;
static void directory_test_counter_set(directory_test_counter *counter, LONG value) {
    InterlockedExchange(counter, value);
}
static LONG directory_test_counter_get(directory_test_counter *counter) {
    return InterlockedCompareExchange(counter, 0, 0);
}
static LONG directory_test_counter_increment(directory_test_counter *counter) {
    return InterlockedIncrement(counter);
}
static void directory_test_yield(void) { Sleep(0); }
#else
typedef pthread_t directory_test_thread;
typedef _Atomic int directory_test_counter;
static void directory_test_counter_set(directory_test_counter *counter, int value) {
    atomic_store_explicit(counter, value, memory_order_release);
}
static int directory_test_counter_get(directory_test_counter *counter) {
    return atomic_load_explicit(counter, memory_order_acquire);
}
static int directory_test_counter_increment(directory_test_counter *counter) {
    return atomic_fetch_add_explicit(counter, 1, memory_order_acq_rel) + 1;
}
static void directory_test_yield(void) { sched_yield(); }
#endif

typedef struct concurrent_directory_context {
#if defined(_WIN32)
    wchar_t directory[MAX_PATH];
#else
    char directory[PATH_MAX];
#endif
    directory_test_counter start;
    directory_test_counter done;
    directory_test_counter mutations;
    directory_test_counter releaseFirstMutation;
} concurrent_directory_context;

#if defined(_WIN32)
static DWORD WINAPI mutate_directory_entries(LPVOID state) {
#else
static void *mutate_directory_entries(void *state) {
#endif
    concurrent_directory_context *context = (concurrent_directory_context *)state;
    while (!directory_test_counter_get(&context->start)) directory_test_yield();
    for (unsigned int index = 0; index < 4096u; ++index) {
#if defined(_WIN32)
        wchar_t path[MAX_PATH];
        HANDLE file;
        int length = _snwprintf(path, MAX_PATH, L"%ls\\race-%04u.tmp",
            context->directory, index);
        if (length < 0 || length >= MAX_PATH) continue;
        file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file == INVALID_HANDLE_VALUE) continue;
        if (CloseHandle(file) && DeleteFileW(path) &&
            directory_test_counter_increment(&context->mutations) == 1) {
            while (!directory_test_counter_get(
                    &context->releaseFirstMutation))
                directory_test_yield();
        }
#else
        char path[PATH_MAX];
        int descriptor;
        int length = snprintf(path, sizeof(path), "%s/race-%04u.tmp",
            context->directory, index);
        if (length < 0 || (size_t)length >= sizeof(path)) continue;
        descriptor = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (descriptor < 0) continue;
        if (close(descriptor) == 0 && unlink(path) == 0 &&
            directory_test_counter_increment(&context->mutations) == 1) {
            while (!directory_test_counter_get(
                    &context->releaseFirstMutation))
                directory_test_yield();
        }
#endif
    }
    directory_test_counter_set(&context->done, 1);
#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static int start_directory_mutator(
    directory_test_thread *thread, concurrent_directory_context *context) {
#if defined(_WIN32)
    *thread = CreateThread(NULL, 0, mutate_directory_entries, context, 0, NULL);
    return *thread != NULL;
#else
    return pthread_create(thread, NULL, mutate_directory_entries, context) == 0;
#endif
}

static int join_directory_mutator(directory_test_thread thread) {
#if defined(_WIN32)
    DWORD result = WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    return result == WAIT_OBJECT_0;
#else
    return pthread_join(thread, NULL) == 0;
#endif
}

static void expect_exception(cx_test_action action, void *state,
    const struct cxcore_System_Reflection_TypeInfo *expectedType) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected a CX exception");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash == expectedType->Hash);
        cx_exception_clear();
    }
}

typedef struct file_copy_context {
    cx_string *source;
    cx_string *destination;
} file_copy_context;

static void copy_file(void *state) {
    file_copy_context *context = (file_copy_context *)state;
    cxcore_System_IO_File_Copy(context->source, context->destination);
}

static void move_file(void *state) {
    file_copy_context *context = (file_copy_context *)state;
    cxcore_System_IO_File_Move(context->source, context->destination);
}

static void move_directory(void *state) {
    file_copy_context *context = (file_copy_context *)state;
    cxcore_System_IO_Directory_Move(context->source, context->destination);
}

static void delete_file(void *state) {
    cxcore_System_IO_File_Delete((cx_string *)state);
}

static void delete_directory_nonrecursive(void *state) {
    cxcore_System_IO_Directory_Delete((cx_string *)state);
}

static void create_directory(void *state) {
    (void)cxcore_System_IO_Directory_CreateDirectory((cx_string *)state);
}

static cx_string *make_string(const char *value) {
    cx_uint length = (cx_uint)strlen(value);
    cx_byte *bytes = length == 0 ? CX_NULL : cxcore_System_Memory_Alloc(length);
    cx_string *result = cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    if (length != 0) memcpy(bytes, value, length);
    cxcore_System_String___constructor__2(result, length, bytes);
    return result;
}

static void assert_string_equal(const cx_string *left, const cx_string *right) {
    assert(left != CX_NULL && right != CX_NULL);
    assert(left->_length == right->_length);
    assert(left->_length == 0 || memcmp(left->_data, right->_data, left->_length) == 0);
}

static void expect_io_exception_path(cx_test_action action, void *state,
    const struct cxcore_System_Reflection_TypeInfo *expectedType,
    const cx_string *expectedPath) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        action(state);
        cx_exception_pop(&frame);
        assert(0 && "expected an I/O exception");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        const struct cxcore_System_String *actualPath;
        struct cxcore_System_Nullable nullablePath;
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash == expectedType->Hash);
        nullablePath = cxcore_System_IO_IOException_Path___const_get(
            (const struct cxcore_System_IO_IOException *)error);
        actualPath = (const struct cxcore_System_String *)
            cxcore_System_Nullable_GetValueChecked(&nullablePath, __FILE__, __LINE__);
        assert_string_equal(actualPath, expectedPath);
        cx_exception_clear();
    }
}

static void expect_directory_move_error_code(
    struct cx_iface_ref enumerator, int expectedErrorCode) {
    union cx_vtable_entry *vtable = (union cx_vtable_entry *)enumerator.vtable;
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)((cx_move_next_fn)vtable[3].function)(enumerator.instance);
        cx_exception_pop(&frame);
        assert(0 && "expected an enumeration I/O exception");
    } else {
        struct cxcore_System_Exception *error = cx_exception_current();
        int actualErrorCode;
        cx_exception_pop(&frame);
        assert(CX_GET_TYPEINFO(error).Hash ==
            cxcore_System_IO_IOException___typeinfo.Hash);
        actualErrorCode =
            cxcore_System_IO_IOException_NativeErrorCode___const_get(
                (const struct cxcore_System_IO_IOException *)error);
        assert(actualErrorCode == expectedErrorCode);
        cx_exception_clear();
    }
}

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

typedef struct m25_mount_point_reparse_buffer {
    ULONG ReparseTag;
    USHORT ReparseDataLength;
    USHORT Reserved;
    USHORT SubstituteNameOffset;
    USHORT SubstituteNameLength;
    USHORT PrintNameOffset;
    USHORT PrintNameLength;
    WCHAR PathBuffer[1];
} m25_mount_point_reparse_buffer;

static DWORD create_directory_junction(
    const wchar_t *linkPath, const wchar_t *targetPath) {
    static const wchar_t dosPrefix[] = L"\\??\\";
    static const wchar_t uncPrefix[] = L"\\??\\UNC\\";
    const wchar_t *targetTail = targetPath;
    const wchar_t *prefix = dosPrefix;
    size_t prefixLength;
    size_t targetLength;
    size_t printLength;
    size_t substituteLength;
    size_t bufferLength;
    size_t dataLength;
    m25_mount_point_reparse_buffer *buffer;
    HANDLE handle;
    DWORD bytesReturned = 0;
    DWORD error;
    if (targetPath[0] == L'\\' && targetPath[1] == L'\\') {
        prefix = uncPrefix;
        targetTail += 2;
    }
    prefixLength = wcslen(prefix);
    targetLength = wcslen(targetTail);
    printLength = wcslen(targetPath);
    substituteLength = prefixLength + targetLength;
    dataLength = 8u + (substituteLength + printLength + 2u) * sizeof(WCHAR);
    bufferLength = offsetof(m25_mount_point_reparse_buffer, PathBuffer) +
        (substituteLength + printLength + 2u) * sizeof(WCHAR);
    if (dataLength > UINT16_MAX || bufferLength > UINT32_MAX)
        return ERROR_INVALID_PARAMETER;
    buffer = (m25_mount_point_reparse_buffer *)calloc(1u, bufferLength);
    if (buffer == NULL) return ERROR_NOT_ENOUGH_MEMORY;
    buffer->ReparseTag = IO_REPARSE_TAG_MOUNT_POINT;
    buffer->ReparseDataLength = (USHORT)dataLength;
    buffer->SubstituteNameOffset = 0u;
    buffer->SubstituteNameLength = (USHORT)(substituteLength * sizeof(WCHAR));
    buffer->PrintNameOffset = (USHORT)((substituteLength + 1u) * sizeof(WCHAR));
    buffer->PrintNameLength = (USHORT)(printLength * sizeof(WCHAR));
    memcpy(buffer->PathBuffer, prefix, prefixLength * sizeof(WCHAR));
    memcpy(buffer->PathBuffer + prefixLength, targetTail,
        (targetLength + 1u) * sizeof(WCHAR));
    memcpy(buffer->PathBuffer + substituteLength + 1u, targetPath,
        (printLength + 1u) * sizeof(WCHAR));

    if (!CreateDirectoryW(linkPath, NULL)) {
        error = GetLastError();
        free(buffer);
        return error;
    }
    handle = CreateFileW(linkPath, GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT |
            FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        RemoveDirectoryW(linkPath);
        free(buffer);
        return error;
    }
    if (!DeviceIoControl(handle, FSCTL_SET_REPARSE_POINT, buffer,
            (DWORD)bufferLength, NULL, 0u, &bytesReturned, NULL)) {
        error = GetLastError();
        CloseHandle(handle);
        RemoveDirectoryW(linkPath);
        free(buffer);
        return error;
    }
    CloseHandle(handle);
    free(buffer);
    return ERROR_SUCCESS;
}
#endif

#if !defined(_WIN32)
static char *copy_path_bytes(const cx_string *path) {
    char *copy = (char *)malloc((size_t)path->_length + 1u);
    assert(copy != NULL);
    memcpy(copy, path->_data, path->_length);
    copy[path->_length] = '\0';
    return copy;
}
#endif

static int create_directory_link(
    const cx_string *linkPath, const cx_string *targetPath, int *canSkip) {
#if defined(_WIN32)
    struct cxcore_System_WideString *wideLink =
        cxcore_System_String_ToWideString(linkPath);
    struct cxcore_System_WideString *wideTarget =
        cxcore_System_String_ToWideString(targetPath);
    wchar_t *nativeLink = copy_wide_string_for_windows_api(wideLink);
    wchar_t *nativeTarget = copy_wide_string_for_windows_api(wideTarget);
    DWORD flags = SYMBOLIC_LINK_FLAG_DIRECTORY;
    int result = 0;
    *canSkip = 0;
    if (nativeLink == NULL || nativeTarget == NULL) {
        free(nativeLink);
        free(nativeTarget);
        return 0;
    }
#if defined(SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE)
    flags |= SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE;
#endif
    if (CreateSymbolicLinkW(nativeLink, nativeTarget, flags)) {
        result = 1;
        goto cleanup;
    }
    {
        DWORD error = GetLastError();
        if (error == ERROR_PRIVILEGE_NOT_HELD || error == ERROR_NOT_SUPPORTED ||
            error == ERROR_INVALID_FUNCTION || error == ERROR_ACCESS_DENIED) {
            DWORD junctionError = create_directory_junction(
                nativeLink, nativeTarget);
            if (junctionError == ERROR_SUCCESS) {
                fputs("Using directory-junction fallback for reparse traversal test.\n",
                    stdout);
                result = 1;
                goto cleanup;
            }
            if (junctionError == ERROR_PRIVILEGE_NOT_HELD ||
                junctionError == ERROR_NOT_SUPPORTED ||
                junctionError == ERROR_INVALID_FUNCTION ||
                junctionError == ERROR_ACCESS_DENIED) *canSkip = 1;
        }
    }
cleanup:
    free(nativeLink);
    free(nativeTarget);
    return result;
#else
    char *linkBytes = copy_path_bytes(linkPath);
    char *targetBytes = copy_path_bytes(targetPath);
    int result = symlink(targetBytes, linkBytes) == 0;
    free(targetBytes);
    free(linkBytes);
    *canSkip = 0;
    return result;
#endif
}

int main(void) {
    cx_string *temporaryPath = cxcore_System_IO_Path_GetTempFileName();
    cx_string *temporaryFilePath;
    cx_string *secondTemporaryPath;
    cx_string *source;
    cx_string *copy;
    cx_string *moved;
    cx_string *originalDirectory;
    cx_string *nestedDirectory;
    cx_string *nestedChild;
    cx_string *nestedFile;
    cx_string *externalDirectory;
    cx_string *externalFile;
    cx_string *directoryLink;
    cx_string *changingDirectory;
    cx_string *changingFileOne;
    cx_string *changingFileTwo;
    cx_string *changingFileThree;
    struct cxcore_System_Collections_Array *entries;
    struct cx_iface_ref enumerable;
    struct cx_iface_ref changingEnumerator;
    union cx_vtable_entry *enumerableVtable;
    union cx_vtable_entry *changingEnumeratorVtable;
    cx_uint changedEnumerationCount = 0u;
    cx_bool directoryLinkCreated;
    int canSkipDirectoryLink;
    assert(cxcore_System_IO_File_Exists(temporaryPath) == CX_TRUE);
    cxcore_System_IO_File_Delete(temporaryPath);
    assert(cxcore_System_IO_File_Exists(temporaryPath) == CX_FALSE);

    cxcore_System_IO_Directory_CreateDirectory(temporaryPath);
    cxcore_System_IO_Directory_CreateDirectory(temporaryPath);
    assert(cxcore_System_IO_Directory_Exists(temporaryPath) == CX_TRUE);
    {
        struct cx_iface_ref failureEnumerable =
            cxcore_System_IO_Directory_EnumerateFiles__2(
                temporaryPath, make_string("*"));
        union cx_vtable_entry *failureEnumerableVtable =
            (union cx_vtable_entry *)failureEnumerable.vtable;
        struct cx_iface_ref failureEnumerator =
            ((cx_get_enumerator_fn)failureEnumerableVtable[1].function)(
                failureEnumerable.instance);
        union cx_vtable_entry *failureEnumeratorVtable =
            (union cx_vtable_entry *)failureEnumerator.vtable;
        assert(failureEnumerator.instance != CX_NULL);
        cx_io_test_inject_directory_enumerator_errors(12345, 23456);
        expect_directory_move_error_code(failureEnumerator, 12345);
        assert(cx_io_test_directory_enumerator_errors_pending() == 0);
        ((cx_dispose_fn)failureEnumeratorVtable[1].function)(
            failureEnumerator.instance);
    }
    source = cxcore_System_IO_Path_Combine(temporaryPath, make_string("source.bin"));
    copy = cxcore_System_IO_Path_Combine(temporaryPath, make_string("copy.bin"));
    moved = cxcore_System_IO_Path_Combine(temporaryPath, make_string("moved.bin"));
    nestedDirectory = cxcore_System_IO_Path_Combine(temporaryPath, make_string("nested"));
    nestedChild = cxcore_System_IO_Path_Combine(nestedDirectory, make_string("child"));
    temporaryFilePath = cxcore_System_IO_Path_GetTempFileName();
    secondTemporaryPath = cxcore_System_IO_Path_GetTempFileName();
    cxcore_System_IO_File_Delete(secondTemporaryPath);

    cxcore_System_IO_File_Copy(temporaryFilePath, source);
    cxcore_System_IO_Directory_CreateDirectory(nestedChild);
    assert(cxcore_System_IO_Directory_Exists(nestedDirectory) == CX_TRUE);
    assert(cxcore_System_IO_Directory_Exists(nestedChild) == CX_TRUE);
    nestedFile = cxcore_System_IO_Path_Combine(nestedChild, make_string("leaf.bin"));
    cxcore_System_IO_File_Copy(temporaryFilePath, nestedFile);
    expect_io_exception_path(delete_directory_nonrecursive, nestedDirectory,
        &cxcore_System_IO_IOException___typeinfo, nestedDirectory);
    assert(cxcore_System_IO_Directory_Exists(nestedDirectory) == CX_TRUE);
    cxcore_System_IO_File_Delete(temporaryFilePath);
    assert(cxcore_System_IO_File_Exists(source) == CX_TRUE);
    cxcore_System_IO_File_Copy(source, copy);
    assert(cxcore_System_IO_File_Exists(copy) == CX_TRUE);
    {
        char componentBytes[301];
        cx_string *tooLongDestination;
        file_copy_context tooLongCopy;
        memset(componentBytes, 'b', sizeof(componentBytes) - 1u);
        componentBytes[sizeof(componentBytes) - 1u] = '\0';
        tooLongDestination = cxcore_System_IO_Path_Combine(
            cxcore_System_IO_Path_GetTempPath(), make_string(componentBytes));
        tooLongCopy = (file_copy_context){
            .source = source, .destination = tooLongDestination
        };
        expect_io_exception_path(copy_file, &tooLongCopy,
            &cxcore_System_IO_PathTooLongException___typeinfo,
            tooLongDestination);
        expect_io_exception_path(create_directory, tooLongDestination,
            &cxcore_System_IO_PathTooLongException___typeinfo,
            tooLongDestination);
    }
    file_copy_context collision = {.source = source, .destination = copy};
    expect_io_exception_path(copy_file, &collision,
        &cxcore_System_IO_IOException___typeinfo, copy);
    expect_io_exception_path(move_file, &collision,
        &cxcore_System_IO_IOException___typeinfo, copy);
    {
        cx_string *missingSource = cxcore_System_IO_Path_GetTempFileName();
        cx_string *missingParent = cxcore_System_IO_Path_GetTempFileName();
        cx_string *missingParentDestination;
        cxcore_System_IO_File_Delete(missingSource);
        cxcore_System_IO_File_Delete(missingParent);
        file_copy_context missingSourceCopy = {
            .source = missingSource, .destination = copy
        };
        expect_io_exception_path(copy_file, &missingSourceCopy,
            &cxcore_System_IO_FileNotFoundException___typeinfo, missingSource);
        missingParentDestination = cxcore_System_IO_Path_Combine(
            missingParent, make_string("new.bin"));
        file_copy_context missingParentCopy = {
            .source = source, .destination = missingParentDestination
        };
        expect_io_exception_path(copy_file, &missingParentCopy,
            &cxcore_System_IO_DirectoryNotFoundException___typeinfo,
            missingParentDestination);
        expect_io_exception_path(move_file, &missingParentCopy,
            &cxcore_System_IO_DirectoryNotFoundException___typeinfo,
            missingParentDestination);
        assert(cxcore_System_IO_File_Exists(source) == CX_TRUE);

        cx_string *moveSourceDirectory = cxcore_System_IO_Path_Combine(
            temporaryPath, make_string("move-source"));
        file_copy_context missingDirectoryParentMove = {
            .source = moveSourceDirectory,
            .destination = cxcore_System_IO_Path_Combine(
                missingParent, make_string("moved-directory"))
        };
        cxcore_System_IO_Directory_CreateDirectory(moveSourceDirectory);
        expect_io_exception_path(move_directory, &missingDirectoryParentMove,
            &cxcore_System_IO_DirectoryNotFoundException___typeinfo,
            missingDirectoryParentMove.destination);
        assert(cxcore_System_IO_Directory_Exists(moveSourceDirectory) == CX_TRUE);
        cxcore_System_IO_Directory_Delete(moveSourceDirectory);

        cx_string *directoryMoveSource = cxcore_System_IO_Path_Combine(
            temporaryPath, make_string("move-collision-source"));
        cx_string *directoryMoveDestination = cxcore_System_IO_Path_Combine(
            temporaryPath, make_string("move-collision-destination"));
        file_copy_context directoryMoveCollision = {
            .source = directoryMoveSource,
            .destination = directoryMoveDestination
        };
        cxcore_System_IO_Directory_CreateDirectory(directoryMoveSource);
        cxcore_System_IO_Directory_CreateDirectory(directoryMoveDestination);
        expect_io_exception_path(move_directory, &directoryMoveCollision,
            &cxcore_System_IO_IOException___typeinfo,
            directoryMoveDestination);
        assert(cxcore_System_IO_Directory_Exists(directoryMoveSource) == CX_TRUE);
        assert(cxcore_System_IO_Directory_Exists(directoryMoveDestination) ==
            CX_TRUE);
        cxcore_System_IO_Directory_Delete(directoryMoveSource);
        cxcore_System_IO_Directory_Delete(directoryMoveDestination);
    }
    cxcore_System_IO_File_Move(copy, moved);
    assert(cxcore_System_IO_File_Exists(copy) == CX_FALSE);
    assert(cxcore_System_IO_File_Exists(moved) == CX_TRUE);

    originalDirectory = cxcore_System_IO_Directory_GetCurrentDirectory();
    cxcore_System_IO_Directory_SetCurrentDirectory(temporaryPath);
    assert_string_equal(cxcore_System_IO_Directory_GetCurrentDirectory(), temporaryPath);
    cxcore_System_IO_Directory_SetCurrentDirectory(originalDirectory);

    cxcore_System_IO_File_Delete(source);
    cxcore_System_IO_File_Delete(moved);
    cxcore_System_IO_Directory_Delete__2(nestedDirectory, CX_TRUE);
    assert(cxcore_System_IO_Directory_Exists(nestedDirectory) == CX_FALSE);

    /* Invalid paths fail at the managed boundary before native calls. */
    expect_exception(delete_file, CX_NULL,
        &cxcore_System_ArgumentNullException___typeinfo);
    {
        const cx_byte embeddedNulPath[] = {'x', 0, 'y'};
        cx_string *invalidPath = cxcore_System_Memory_Alloc(
            (cx_uint)sizeof(*invalidPath));
        cx_byte *pathBytes = cxcore_System_Memory_Alloc(
            (cx_uint)sizeof(embeddedNulPath));
        memcpy(pathBytes, embeddedNulPath, sizeof(embeddedNulPath));
        cxcore_System_String___constructor__2(invalidPath,
            (cx_uint)sizeof(embeddedNulPath), pathBytes);
        assert(cxcore_System_IO_File_Exists(invalidPath) == CX_FALSE);
        expect_exception(delete_file, invalidPath,
            &cxcore_System_ArgumentException___typeinfo);
    }

    changingDirectory = cxcore_System_IO_Path_Combine(
        temporaryPath, make_string("changing"));
    cxcore_System_IO_Directory_CreateDirectory(changingDirectory);
    changingFileOne = cxcore_System_IO_Path_Combine(
        changingDirectory, make_string("one.txt"));
    changingFileTwo = cxcore_System_IO_Path_Combine(
        changingDirectory, make_string("two.txt"));
    changingFileThree = cxcore_System_IO_Path_Combine(
        changingDirectory, make_string("three.txt"));
    cxcore_System_IO_File_WriteAllText(changingFileOne, make_string("one"));
    cxcore_System_IO_File_WriteAllText(changingFileTwo, make_string("two"));
    enumerable = cxcore_System_IO_Directory_EnumerateFiles__2(
        changingDirectory, make_string("*"));
    assert(enumerable.vtable != CX_NULL && enumerable.instance != CX_NULL);
    enumerableVtable = (union cx_vtable_entry *)enumerable.vtable;
    changingEnumerator = ((cx_get_enumerator_fn)enumerableVtable[1].function)(
        enumerable.instance);
    assert(changingEnumerator.vtable != CX_NULL &&
        changingEnumerator.instance != CX_NULL);
    changingEnumeratorVtable =
        (union cx_vtable_entry *)changingEnumerator.vtable;
    assert(((cx_move_next_fn)changingEnumeratorVtable[3].function)(
        changingEnumerator.instance) == CX_TRUE);
    cxcore_System_IO_File_Delete(changingFileOne);
    cxcore_System_IO_File_Delete(changingFileTwo);
    cxcore_System_IO_File_WriteAllText(changingFileThree, make_string("three"));
    while (((cx_move_next_fn)changingEnumeratorVtable[3].function)(
            changingEnumerator.instance) == CX_TRUE) {
        changedEnumerationCount += 1u;
        assert(changedEnumerationCount <= 4u);
    }
    ((cx_dispose_fn)changingEnumeratorVtable[1].function)(
        changingEnumerator.instance);
    cxcore_System_IO_File_Delete(changingFileThree);
    cxcore_System_IO_Directory_Delete(changingDirectory);

    /* A separate native thread mutates entries while lazy enumeration runs. */
    {
        cx_string *racingDirectory = cxcore_System_IO_Path_Combine(
            temporaryPath, make_string("racing"));
        struct cx_iface_ref racingEnumerable;
        struct cx_iface_ref racingEnumerator;
        union cx_vtable_entry *racingEnumerableVtable;
        union cx_vtable_entry *racingEnumeratorVtable;
        concurrent_directory_context raceContext = {0};
        directory_test_thread mutator;
        cx_uint observedEntries = 0u;
        int observedMutationDuringEnumeration = 0;
        cxcore_System_IO_Directory_CreateDirectory(racingDirectory);
        for (unsigned int index = 0; index < 128u; ++index) {
            char name[32];
            (void)snprintf(name, sizeof(name), "stable-%04u.txt", index);
            cxcore_System_IO_File_WriteAllText(
                cxcore_System_IO_Path_Combine(racingDirectory, make_string(name)),
                make_string("stable"));
        }
#if defined(_WIN32)
        {
            struct cxcore_System_WideString *wideDirectory =
                cxcore_System_String_ToWideString(racingDirectory);
            cx_uint length = cxcore_System_WideString_Length___const_get(
                wideDirectory);
            assert(length < MAX_PATH);
            memcpy(raceContext.directory, wideDirectory->_data,
                (size_t)length * sizeof(wchar_t));
            raceContext.directory[length] = L'\0';
        }
#else
        assert(racingDirectory->_length < sizeof(raceContext.directory));
        memcpy(raceContext.directory, racingDirectory->_data,
            racingDirectory->_length);
        raceContext.directory[racingDirectory->_length] = '\0';
#endif
        racingEnumerable = cxcore_System_IO_Directory_EnumerateFiles__2(
            racingDirectory, make_string("*"));
        racingEnumerableVtable = (union cx_vtable_entry *)racingEnumerable.vtable;
        racingEnumerator = ((cx_get_enumerator_fn)racingEnumerableVtable[1].function)(
            racingEnumerable.instance);
        racingEnumeratorVtable =
            (union cx_vtable_entry *)racingEnumerator.vtable;
        assert(start_directory_mutator(&mutator, &raceContext));
        assert(((cx_move_next_fn)racingEnumeratorVtable[3].function)(
            racingEnumerator.instance) == CX_TRUE);
        observedEntries += 1u;
        directory_test_counter_set(&raceContext.start, 1);
        while (directory_test_counter_get(&raceContext.mutations) == 0 &&
            !directory_test_counter_get(&raceContext.done))
            directory_test_yield();
        if (directory_test_counter_get(&raceContext.mutations) != 0 &&
            !directory_test_counter_get(&raceContext.done))
            observedMutationDuringEnumeration = 1;
        directory_test_counter_set(&raceContext.releaseFirstMutation, 1);
        while (((cx_move_next_fn)racingEnumeratorVtable[3].function)(
                racingEnumerator.instance) == CX_TRUE) {
            observedEntries += 1u;
            if (directory_test_counter_get(&raceContext.mutations) != 0 &&
                !directory_test_counter_get(&raceContext.done))
                observedMutationDuringEnumeration = 1;
            assert(observedEntries <= 5000u);
            if (!directory_test_counter_get(&raceContext.done))
                directory_test_yield();
        }
        ((cx_dispose_fn)racingEnumeratorVtable[1].function)(
            racingEnumerator.instance);
        assert(join_directory_mutator(mutator));
        assert(directory_test_counter_get(&raceContext.done));
        assert(directory_test_counter_get(&raceContext.mutations) > 0);
        assert(observedMutationDuringEnumeration);
        assert(observedEntries >= 128u);
        cxcore_System_IO_Directory_Delete__2(racingDirectory, CX_TRUE);
    }

    externalDirectory = cxcore_System_IO_Path_GetTempFileName();
    cxcore_System_IO_File_Delete(externalDirectory);
    cxcore_System_IO_Directory_CreateDirectory(externalDirectory);
    externalFile = cxcore_System_IO_Path_Combine(
        externalDirectory, make_string("outside.bin"));
    cxcore_System_IO_File_WriteAllText(externalFile, make_string("outside"));
    directoryLink = cxcore_System_IO_Path_Combine(
        temporaryPath, make_string("outside-link"));
    directoryLinkCreated = create_directory_link(
        directoryLink, externalDirectory, &canSkipDirectoryLink)
        ? CX_TRUE : CX_FALSE;
    if (!directoryLinkCreated && !canSkipDirectoryLink) {
        fputs("Failed to create directory symlink for traversal test.\n", stderr);
        return 1;
    }
    if (!directoryLinkCreated) {
        fputs("SKIP directory symlink traversal: host privilege/support unavailable.\n",
            stdout);
    }
    cxcore_System_IO_Directory_Move(temporaryPath, secondTemporaryPath);
    assert(cxcore_System_IO_Directory_Exists(temporaryPath) == CX_FALSE);
    assert(cxcore_System_IO_Directory_Exists(secondTemporaryPath) == CX_TRUE);

    entries = cxcore_System_IO_Directory_GetFiles__3(secondTemporaryPath,
        make_string("*"), cxcore_System_IO_SearchOption_AllDirectories);
    assert(entries->_length == 0u);
    if (directoryLinkCreated) {
        entries = cxcore_System_IO_Directory_GetDirectories(secondTemporaryPath);
        assert(entries->_length == 1u);
        assert_string_equal(((cx_string **)entries->_data)[0],
            cxcore_System_IO_Path_Combine(secondTemporaryPath,
                make_string("outside-link")));
    }
    cxcore_System_IO_Directory_Delete__2(secondTemporaryPath, CX_TRUE);
    assert(cxcore_System_IO_Directory_Exists(secondTemporaryPath) == CX_FALSE);
    assert(cxcore_System_IO_Directory_Exists(externalDirectory) == CX_TRUE);
    assert(cxcore_System_IO_File_Exists(externalFile) == CX_TRUE);
    cxcore_System_IO_Directory_Delete__2(externalDirectory, CX_TRUE);
    assert(cxcore_System_IO_Directory_Exists(externalDirectory) == CX_FALSE);
    return 0;
}
