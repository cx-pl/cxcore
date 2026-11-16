#include "../../../platform.h"
#ifdef CX_PLATFORM_WIN

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "../../../common/cxio.internal.h"

static int cx_win_separator(wchar_t value) {
    return value == L'\\' || value == L'/';
}

static size_t cx_win_root_length(const wchar_t *path, size_t length) {
    size_t index;
    if (length >= 3 && path[1] == L':' && cx_win_separator(path[2])) return 3;
    if (length >= 2 && cx_win_separator(path[0]) && cx_win_separator(path[1])) {
        index = 2;
        if (length >= 4 && path[2] == L'?' && cx_win_separator(path[3])) {
            index = 4;
            if (length >= 8 && _wcsnicmp(path + 4, L"UNC\\", 4) == 0) index = 8;
        }
        while (index < length && !cx_win_separator(path[index])) ++index;
        if (index < length) ++index;
        while (index < length && !cx_win_separator(path[index])) ++index;
        if (index < length) ++index;
        return index;
    }
    return 0;
}

static wchar_t *cx_win_join_base(
    const wchar_t *base, size_t baseLength, const wchar_t *path,
    size_t pathLength, size_t *resultLength, DWORD *error) {
    int rooted = pathLength != 0 && cx_win_separator(path[0]);
    int hasDrive = pathLength >= 2 && path[1] == L':';
    int fullyQualified =
        (hasDrive && pathLength >= 3 && cx_win_separator(path[2])) ||
        (pathLength >= 2 && cx_win_separator(path[0]) &&
         cx_win_separator(path[1]));
    size_t rootLength;
    size_t prefixLength;
    size_t tailStart;
    size_t separatorLength;
    wchar_t *joined;

    if (fullyQualified) {
        joined = (wchar_t *)malloc((pathLength + 1) * sizeof(wchar_t));
        if (joined == NULL) { *error = ERROR_NOT_ENOUGH_MEMORY; return NULL; }
        memcpy(joined, path, pathLength * sizeof(wchar_t));
        joined[pathLength] = L'\0';
        *resultLength = pathLength;
        return joined;
    }

    rootLength = cx_win_root_length(base, baseLength);
    if (hasDrive) {
        if (baseLength < 2 || towupper(path[0]) != towupper(base[0])) {
            *error = ERROR_INVALID_DRIVE;
            return NULL;
        }
        prefixLength = baseLength;
        tailStart = 2;
        while (tailStart < pathLength && cx_win_separator(path[tailStart])) ++tailStart;
    } else if (rooted) {
        if (rootLength == 0) { *error = ERROR_INVALID_NAME; return NULL; }
        prefixLength = rootLength;
        tailStart = 0;
        while (tailStart < pathLength && cx_win_separator(path[tailStart])) ++tailStart;
    } else {
        prefixLength = baseLength;
        tailStart = 0;
    }

    separatorLength = prefixLength != 0 && !cx_win_separator(base[prefixLength - 1])
        ? 1u : 0u;
    if (prefixLength > (SIZE_MAX / sizeof(wchar_t)) - pathLength - separatorLength - 1u) {
        *error = ERROR_NOT_ENOUGH_MEMORY;
        return NULL;
    }
    joined = (wchar_t *)malloc(
        (prefixLength + separatorLength + pathLength - tailStart + 1u) * sizeof(wchar_t));
    if (joined == NULL) { *error = ERROR_NOT_ENOUGH_MEMORY; return NULL; }
    memcpy(joined, base, prefixLength * sizeof(wchar_t));
    if (separatorLength != 0) joined[prefixLength] = L'\\';
    memcpy(joined + prefixLength + separatorLength, path + tailStart,
        (pathLength - tailStart) * sizeof(wchar_t));
    *resultLength = prefixLength + separatorLength + pathLength - tailStart;
    joined[*resultLength] = L'\0';
    return joined;
}

int cx_platform_io_full_path(
    const void *pathValue, size_t pathLength, const void *baseValue,
    size_t basePathLength, void **result, size_t *resultLength,
    int *nativeErrorCode) {
    const wchar_t *path = (const wchar_t *)pathValue;
    const wchar_t *base = (const wchar_t *)baseValue;
    wchar_t *input = NULL;
    wchar_t *output = NULL;
    DWORD error = ERROR_SUCCESS;
    DWORD capacity = MAX_PATH;
    size_t inputLength = pathLength;
    int hasBase = base != NULL;

    *result = NULL;
    *resultLength = 0;
    *nativeErrorCode = 0;
    if (hasBase) {
        input = cx_win_join_base(base, basePathLength, path, pathLength,
            &inputLength, &error);
        if (input == NULL) { *nativeErrorCode = (int)error; return 0; }
        path = input;
    }

    for (;;) {
        DWORD length;
        output = (wchar_t *)malloc((size_t)capacity * sizeof(wchar_t));
        if (output == NULL) {
            free(input);
            *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
            return 0;
        }
        length = GetFullPathNameW(path, capacity, output, NULL);
        if (length == 0) {
            error = GetLastError();
            free(input);
            free(output);
            *nativeErrorCode = (int)error;
            return 0;
        }
        if (length < capacity) {
            *result = output;
            *resultLength = (size_t)length;
            free(input);
            return 1;
        }
        free(output);
        output = NULL;
        if (length == MAXDWORD) {
            free(input);
            *nativeErrorCode = (int)ERROR_FILENAME_EXCED_RANGE;
            return 0;
        }
        capacity = length + 1u;
    }
}

int cx_platform_io_temp_path(
    void **result, size_t *resultLength, int *nativeErrorCode) {
    DWORD capacity = MAX_PATH;
    DWORD length;
    wchar_t *path;
    for (;;) {
        path = (wchar_t *)malloc((size_t)capacity * sizeof(wchar_t));
        if (path == NULL) {
            *nativeErrorCode = (int)ERROR_NOT_ENOUGH_MEMORY;
            return 0;
        }
        length = GetTempPathW(capacity, path);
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
        if (length >= SIZE_MAX / sizeof(wchar_t)) {
            *nativeErrorCode = (int)ERROR_FILENAME_EXCED_RANGE;
            return 0;
        }
        capacity = length + 1u;
    }
}

int cx_platform_io_temp_file(
    void **result, size_t *resultLength, int *nativeErrorCode) {
    wchar_t directory[MAX_PATH];
    wchar_t path[MAX_PATH];
    DWORD directoryLength = GetTempPathW(MAX_PATH, directory);
    UINT value;
    size_t length;
    wchar_t *copy;
    if (directoryLength == 0 || directoryLength >= MAX_PATH) {
        *nativeErrorCode = directoryLength == 0
            ? (int)GetLastError() : (int)ERROR_FILENAME_EXCED_RANGE;
        return 0;
    }
    value = GetTempFileNameW(directory, L"cx", 0, path);
    if (value == 0) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    length = wcslen(path);
    copy = (wchar_t *)malloc((length + 1u) * sizeof(wchar_t));
    if (copy == NULL) {
        DWORD error = ERROR_NOT_ENOUGH_MEMORY;
        (void)DeleteFileW(path);
        *nativeErrorCode = (int)error;
        return 0;
    }
    memcpy(copy, path, (length + 1u) * sizeof(wchar_t));
    *result = copy;
    *resultLength = length;
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_WIN
