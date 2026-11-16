#include "../../../platform.h"
#ifdef CX_PLATFORM_WIN

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "../../../common/cxio.internal.h"

int cx_platform_file_exists(const void *path, int *nativeErrorCode) {
    DWORD attributes = GetFileAttributesW((const wchar_t *)path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

int cx_platform_file_delete(const void *path, int *nativeErrorCode) {
    if (!DeleteFileW((const wchar_t *)path)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_copy(
    const void *source, const void *destination, int overwrite,
    int *nativeErrorCode, int *failedDestination, int *isMissingDirectory) {
    DWORD attributes;
    DWORD error;
    *failedDestination = 0;
    *isMissingDirectory = 0;
    if (!CopyFileW((const wchar_t *)source, (const wchar_t *)destination,
            overwrite ? FALSE : TRUE)) {
        error = GetLastError();
        *nativeErrorCode = (int)error;
        if (error == ERROR_PATH_NOT_FOUND || error == ERROR_ACCESS_DENIED ||
            error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS) {
            attributes = GetFileAttributesW((const wchar_t *)source);
            *failedDestination = attributes != INVALID_FILE_ATTRIBUTES;
        }
        *isMissingDirectory = error == ERROR_PATH_NOT_FOUND;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_move(
    const void *source, const void *destination, int *nativeErrorCode,
    int *failedDestination, int *isMissingDirectory) {
    DWORD attributes;
    DWORD error;
    *failedDestination = 0;
    *isMissingDirectory = 0;
    if (!MoveFileW((const wchar_t *)source, (const wchar_t *)destination)) {
        error = GetLastError();
        *nativeErrorCode = (int)error;
        if (error == ERROR_PATH_NOT_FOUND || error == ERROR_ACCESS_DENIED ||
            error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) {
            attributes = GetFileAttributesW((const wchar_t *)source);
            *failedDestination = attributes != INVALID_FILE_ATTRIBUTES;
        }
        *isMissingDirectory = error == ERROR_PATH_NOT_FOUND;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_WIN
