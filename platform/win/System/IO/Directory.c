#include "../../../platform.h"
#ifdef CX_PLATFORM_WIN

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "../../../common/cxio.internal.h"

int cx_platform_directory_exists(const void *path, int *nativeErrorCode) {
    DWORD attributes = GetFileAttributesW((const wchar_t *)path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static int cx_platform_directory_create_one(const wchar_t *path, int *nativeErrorCode) {
    DWORD error;
    if (CreateDirectoryW(path, NULL)) {
        *nativeErrorCode = 0;
        return 1;
    }
    error = GetLastError();
    if (error == ERROR_ALREADY_EXISTS) {
        DWORD attributes = GetFileAttributesW(path);
        if (attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            *nativeErrorCode = 0;
            return 1;
        }
        error = GetLastError();
        if (error == ERROR_SUCCESS) error = ERROR_ALREADY_EXISTS;
    }
    *nativeErrorCode = (int)error;
    return 0;
}

static size_t cx_platform_directory_root_length(const wchar_t *path) {
    size_t index;
    if (((path[0] >= L'A' && path[0] <= L'Z') ||
         (path[0] >= L'a' && path[0] <= L'z')) && path[1] == L':')
        return (path[2] == L'\\' || path[2] == L'/') ? 3u : 2u;
    if (path[0] != L'\\' && path[0] != L'/') return 0u;
    if (path[1] != L'\\' && path[1] != L'/') return 1u;
    index = 2u;
    while (path[index] != L'\0' && path[index] != L'\\' && path[index] != L'/')
        index += 1u;
    while (path[index] == L'\\' || path[index] == L'/') index += 1u;
    while (path[index] != L'\0' && path[index] != L'\\' && path[index] != L'/')
        index += 1u;
    return index;
}

int cx_platform_directory_create(const void *path, int *nativeErrorCode) {
    const wchar_t *value = (const wchar_t *)path;
    size_t length = wcslen(value);
    size_t rootLength = cx_platform_directory_root_length(value);
    wchar_t *prefix;
    size_t index;
    int succeeded;
    if (length > SIZE_MAX / sizeof(wchar_t) - 1u) {
        *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
        return 0;
    }
    prefix = (wchar_t *)malloc((length + 1u) * sizeof(wchar_t));
    if (prefix == NULL) {
        *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
        return 0;
    }
    memcpy(prefix, value, (length + 1u) * sizeof(wchar_t));
    for (index = rootLength; index < length; ++index) {
        if ((prefix[index] != L'\\' && prefix[index] != L'/') || index == 0)
            continue;
        prefix[index] = L'\0';
        succeeded = cx_platform_directory_create_one(prefix, nativeErrorCode);
        prefix[index] = value[index];
        if (!succeeded) {
            free(prefix);
            return 0;
        }
    }
    succeeded = cx_platform_directory_create_one(prefix, nativeErrorCode);
    free(prefix);
    return succeeded;
}

static int cx_platform_directory_remove_tree(const wchar_t *path, int *nativeErrorCode) {
    DWORD attributes = GetFileAttributesW(path);
    size_t pathLength;
    size_t baseLength;
    size_t patternLength;
    wchar_t *pattern;
    WIN32_FIND_DATAW entry;
    HANDLE search;
    *nativeErrorCode = 0;
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0) {
            *nativeErrorCode = (int)ERROR_DIRECTORY;
            return 0;
        }
        if (!DeleteFileW(path)) {
            *nativeErrorCode = (int)GetLastError();
            return 0;
        }
        *nativeErrorCode = 0;
        return 1;
    }
    if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        if (!RemoveDirectoryW(path)) {
            *nativeErrorCode = (int)GetLastError();
            return 0;
        }
        *nativeErrorCode = 0;
        return 1;
    }
    pathLength = wcslen(path);
    baseLength = pathLength;
    if (pathLength > (SIZE_MAX / sizeof(wchar_t)) - 3u) {
        *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
        return 0;
    }
    pattern = (wchar_t *)malloc((pathLength + 3u) * sizeof(wchar_t));
    if (pattern == NULL) {
        *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
        return 0;
    }
    memcpy(pattern, path, pathLength * sizeof(wchar_t));
    patternLength = baseLength;
    if (patternLength != 0 && pattern[patternLength - 1u] != L'\\' &&
        pattern[patternLength - 1u] != L'/') pattern[patternLength++] = L'\\';
    pattern[patternLength++] = L'*';
    pattern[patternLength] = L'\0';
    search = FindFirstFileW(pattern, &entry);
    free(pattern);
    if (search == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND) {
            *nativeErrorCode = (int)error;
            return 0;
        }
    } else {
        do {
            size_t nameLength;
            size_t childLength;
            wchar_t *child;
            int succeeded;
            if ((entry.cFileName[0] == L'.' && entry.cFileName[1] == L'\0') ||
                (entry.cFileName[0] == L'.' && entry.cFileName[1] == L'.' &&
                 entry.cFileName[2] == L'\0')) continue;
            nameLength = wcslen(entry.cFileName);
            child = (wchar_t *)malloc((baseLength + nameLength + 2u) * sizeof(wchar_t));
            if (child == NULL) {
                FindClose(search);
                *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
                return 0;
            }
            memcpy(child, path, baseLength * sizeof(wchar_t));
            childLength = baseLength;
            if (childLength != 0 && child[childLength - 1u] != L'\\' &&
                child[childLength - 1u] != L'/') child[childLength++] = L'\\';
            memcpy(child + childLength, entry.cFileName,
                (nameLength + 1u) * sizeof(wchar_t));
            if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 &&
                (entry.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0)
                succeeded = cx_platform_directory_remove_tree(child, nativeErrorCode);
            else if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
                succeeded = RemoveDirectoryW(child) != 0;
            else
                succeeded = DeleteFileW(child) != 0;
            if (!succeeded) {
                if (*nativeErrorCode == 0) *nativeErrorCode = (int)GetLastError();
                free(child);
                FindClose(search);
                return 0;
            }
            free(child);
        } while (FindNextFileW(search, &entry));
        if (GetLastError() != ERROR_NO_MORE_FILES) {
            *nativeErrorCode = (int)GetLastError();
            FindClose(search);
            return 0;
        }
        FindClose(search);
    }
    if (!RemoveDirectoryW(path)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_delete(
    const void *path, int recursive, int *nativeErrorCode) {
    if (recursive)
        return cx_platform_directory_remove_tree((const wchar_t *)path, nativeErrorCode);
    if (!RemoveDirectoryW((const wchar_t *)path)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_move(
    const void *source, const void *destination, int *nativeErrorCode,
    int *failedDestination) {
    DWORD error;
    DWORD attributes;
    *failedDestination = 0;
    if (!MoveFileW((const wchar_t *)source, (const wchar_t *)destination)) {
        error = GetLastError();
        *nativeErrorCode = (int)error;
        if (error == ERROR_PATH_NOT_FOUND || error == ERROR_ALREADY_EXISTS ||
            error == ERROR_FILE_EXISTS) {
            attributes = GetFileAttributesW((const wchar_t *)source);
            *failedDestination = attributes != INVALID_FILE_ATTRIBUTES;
        }
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_get_current(
    void **result, size_t *resultLength, int *nativeErrorCode) {
    DWORD capacity = MAX_PATH;
    wchar_t *path;
    *result = NULL;
    *resultLength = 0;
    for (;;) {
        DWORD length;
        path = (wchar_t *)malloc((size_t)capacity * sizeof(wchar_t));
        if (path == NULL) { *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY; return 0; }
        length = GetCurrentDirectoryW(capacity, path);
        if (length == 0) {
            *nativeErrorCode = (int)GetLastError();
            free(path);
            return 0;
        }
        if (length < capacity) {
            *result = path;
            *resultLength = (size_t)length;
            *nativeErrorCode = 0;
            return 1;
        }
        free(path);
        if (length == MAXDWORD) { *nativeErrorCode = (int)ERROR_FILENAME_EXCED_RANGE; return 0; }
        capacity = length + 1u;
    }
}

int cx_platform_directory_set_current(const void *path, int *nativeErrorCode) {
    if (!SetCurrentDirectoryW((const wchar_t *)path)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

typedef struct cx_win_directory_enumerator {
    HANDLE handle;
    WIN32_FIND_DATAW entry;
    int firstPending;
    int finished;
} cx_win_directory_enumerator;

void *cx_platform_directory_enumerator_open(
    const void *path, int *nativeErrorCode) {
    const wchar_t *directory = (const wchar_t *)path;
    size_t directoryLength = wcslen(directory);
    int separatorNeeded = directoryLength != 0 &&
        directory[directoryLength - 1u] != L'\\' &&
        directory[directoryLength - 1u] != L'/';
    size_t patternLength = directoryLength + (size_t)separatorNeeded + 1u;
    wchar_t *pattern;
    cx_win_directory_enumerator *enumerator;
    if (patternLength > SIZE_MAX / sizeof(wchar_t) - 1u) {
        *nativeErrorCode = (int)ERROR_FILENAME_EXCED_RANGE;
        return NULL;
    }
    pattern = (wchar_t *)malloc((patternLength + 1u) * sizeof(wchar_t));
    if (pattern == NULL) {
        *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
        return NULL;
    }
    memcpy(pattern, directory, directoryLength * sizeof(wchar_t));
    if (separatorNeeded) pattern[directoryLength++] = L'\\';
    pattern[directoryLength++] = L'*';
    pattern[directoryLength] = L'\0';
    enumerator = (cx_win_directory_enumerator *)calloc(1, sizeof(*enumerator));
    if (enumerator == NULL) {
        free(pattern);
        *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
        return NULL;
    }
    enumerator->handle = FindFirstFileW(pattern, &enumerator->entry);
    free(pattern);
    if (enumerator->handle == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND) {
            enumerator->finished = 1;
            *nativeErrorCode = 0;
            return enumerator;
        }
        free(enumerator);
        *nativeErrorCode = (int)error;
        return NULL;
    }
    enumerator->firstPending = 1;
    return enumerator;
}

int cx_platform_directory_enumerator_next(
    void *handle, void **name, size_t *nameLength, int *isDirectory,
    int *isLink, int *nativeErrorCode) {
    cx_win_directory_enumerator *enumerator =
        (cx_win_directory_enumerator *)handle;
    if (enumerator == NULL) {
        *nativeErrorCode = (int)ERROR_INVALID_HANDLE;
        return -1;
    }
    while (!enumerator->finished) {
        size_t length;
        wchar_t *copy;
        if (enumerator->firstPending) {
            enumerator->firstPending = 0;
        } else if (!FindNextFileW(enumerator->handle, &enumerator->entry)) {
            DWORD error = GetLastError();
            if (error == ERROR_NO_MORE_FILES) {
                enumerator->finished = 1;
                return 0;
            }
            *nativeErrorCode = (int)error;
            return -1;
        }
        if ((enumerator->entry.cFileName[0] == L'.' &&
             enumerator->entry.cFileName[1] == L'\0') ||
            (enumerator->entry.cFileName[0] == L'.' &&
             enumerator->entry.cFileName[1] == L'.' &&
             enumerator->entry.cFileName[2] == L'\0')) {
            continue;
        }
        length = wcslen(enumerator->entry.cFileName);
        if (length > SIZE_MAX / sizeof(wchar_t) - 1u) {
            *nativeErrorCode = (int)ERROR_FILENAME_EXCED_RANGE;
            return -1;
        }
        copy = (wchar_t *)malloc((length + 1u) * sizeof(wchar_t));
        if (copy == NULL) {
            *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
            return -1;
        }
        memcpy(copy, enumerator->entry.cFileName, (length + 1u) * sizeof(wchar_t));
        *name = copy;
        *nameLength = length;
        *isDirectory = (enumerator->entry.dwFileAttributes &
            FILE_ATTRIBUTE_DIRECTORY) != 0;
        *isLink = (enumerator->entry.dwFileAttributes &
            FILE_ATTRIBUTE_REPARSE_POINT) != 0;
        return 1;
    }
    return 0;
}

int cx_platform_directory_enumerator_close(
    void *handle, int *nativeErrorCode) {
    cx_win_directory_enumerator *enumerator =
        (cx_win_directory_enumerator *)handle;
    int succeeded = 1;
    if (enumerator == NULL) return 1;
    if (enumerator->handle != INVALID_HANDLE_VALUE &&
        !FindClose(enumerator->handle)) {
        *nativeErrorCode = (int)GetLastError();
        succeeded = 0;
    }
    free(enumerator);
    return succeeded;
}

static int64_t cx_win_filetime_ms(const FILETIME *time) {
    ULARGE_INTEGER ticks;
    ticks.LowPart = time->dwLowDateTime;
    ticks.HighPart = time->dwHighDateTime;
    return (int64_t)(ticks.QuadPart / UINT64_C(10000)) +
        INT64_C(50491123200000);
}

int cx_platform_file_system_info(
    const void *path, int directoryKind, uint32_t *attributes, uint64_t *length,
    int64_t *creationTimeMs, int64_t *lastAccessTimeMs,
    int64_t *lastWriteTimeMs, int *nativeErrorCode) {
    const wchar_t *nativePath = (const wchar_t *)path;
    DWORD nativeAttributes = GetFileAttributesW(nativePath);
    HANDLE handle;
    BY_HANDLE_FILE_INFORMATION info;
    int actualDirectory;
    if (nativeAttributes == INVALID_FILE_ATTRIBUTES) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    actualDirectory = (nativeAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    if ((directoryKind != 0) != actualDirectory) return 0;
    handle = CreateFileW(nativePath, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    if (!GetFileInformationByHandle(handle, &info)) {
        *nativeErrorCode = (int)GetLastError();
        CloseHandle(handle);
        return 0;
    }
    if (!CloseHandle(handle)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *attributes = (uint32_t)nativeAttributes;
    *length = ((uint64_t)info.nFileSizeHigh << 32) | info.nFileSizeLow;
    *creationTimeMs = cx_win_filetime_ms(&info.ftCreationTime);
    *lastAccessTimeMs = cx_win_filetime_ms(&info.ftLastAccessTime);
    *lastWriteTimeMs = cx_win_filetime_ms(&info.ftLastWriteTime);
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_system_set_time(
    const void *path, int directoryKind, int timeKind, int64_t milliseconds,
    int *nativeErrorCode) {
    DWORD attributes = GetFileAttributesW((const wchar_t *)path);
    HANDLE handle;
    ULARGE_INTEGER ticks;
    FILETIME value;
    FILETIME *creation = NULL;
    FILETIME *access = NULL;
    FILETIME *write = NULL;
    int actualDirectory;
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    actualDirectory = (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    if ((directoryKind != 0) != actualDirectory) {
        *nativeErrorCode = (int)ERROR_FILE_NOT_FOUND;
        return 0;
    }
    if (timeKind == 2) {
        creation = &value;
    } else if (timeKind == 0) {
        access = &value;
    } else {
        write = &value;
    }
    if (milliseconds < INT64_C(50491123200000)) {
        *nativeErrorCode = (int)ERROR_INVALID_PARAMETER;
        return 0;
    }
    ticks.QuadPart = (uint64_t)(milliseconds - INT64_C(50491123200000)) *
        UINT64_C(10000);
    value.dwLowDateTime = ticks.LowPart;
    value.dwHighDateTime = ticks.HighPart;
    handle = CreateFileW((const wchar_t *)path, FILE_WRITE_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    if (!SetFileTime(handle, creation, access, write)) {
        *nativeErrorCode = (int)GetLastError();
        CloseHandle(handle);
        return 0;
    }
    if (!CloseHandle(handle)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_system_set_read_only(
    const void *path, int directoryKind, int readOnly,
    int *nativeErrorCode) {
    const wchar_t *nativePath = (const wchar_t *)path;
    DWORD current = GetFileAttributesW(nativePath);
    int actualDirectory;
    if (current == INVALID_FILE_ATTRIBUTES) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    actualDirectory = (current & FILE_ATTRIBUTE_DIRECTORY) != 0;
    if ((directoryKind != 0) != actualDirectory) {
        *nativeErrorCode = (int)ERROR_FILE_NOT_FOUND;
        return 0;
    }
    if (readOnly) current |= FILE_ATTRIBUTE_READONLY;
    else current &= ~(DWORD)FILE_ATTRIBUTE_READONLY;
    if (!SetFileAttributesW(nativePath, current)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_WIN
