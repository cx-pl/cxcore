#include "../../../platform.h"
#ifdef CX_PLATFORM_WIN

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "../../../common/cxio.internal.h"

static DWORD cx_win_file_access(int access, int append) {
    if (append) return FILE_APPEND_DATA | FILE_READ_ATTRIBUTES | SYNCHRONIZE;
    if (access == 0) return GENERIC_READ;
    if (access == 1) return GENERIC_WRITE;
    return GENERIC_READ | GENERIC_WRITE;
}

static int cx_win_path_component_too_long(const wchar_t *path) {
    size_t componentLength = 0;
    while (*path != L'\0') {
        if (*path == L'\\' || *path == L'/') {
            componentLength = 0;
        } else if (++componentLength > 255u) {
            return 1;
        }
        ++path;
    }
    return 0;
}

int cx_platform_file_stream_open(
    const void *path, int mode, int access, int share, void **handle,
    int *nativeErrorCode, int *isMissingDirectory, int *isPathTooLong) {
    static const DWORD creationModes[] = {
        CREATE_NEW, CREATE_ALWAYS, OPEN_EXISTING, OPEN_ALWAYS,
        TRUNCATE_EXISTING, OPEN_ALWAYS
    };
    DWORD shareMode = 0;
    HANDLE opened;
    *isPathTooLong = 0;
    if (mode < 0 || mode > 5 || access < 0 || access > 2 ||
        share < 0 || (share & ~7) != 0) {
        *nativeErrorCode = ERROR_INVALID_PARAMETER;
        return 0;
    }
    if (share & 1) shareMode |= FILE_SHARE_READ;
    if (share & 2) shareMode |= FILE_SHARE_WRITE;
    if (share & 4) shareMode |= FILE_SHARE_DELETE;
    opened = CreateFileW((const wchar_t *)path,
        cx_win_file_access(access, mode == 5), shareMode, NULL,
        creationModes[mode], FILE_ATTRIBUTE_NORMAL, NULL);
    if (opened == INVALID_HANDLE_VALUE) {
        *nativeErrorCode = (int)GetLastError();
        *isMissingDirectory = 0;
        *isPathTooLong = *nativeErrorCode == ERROR_FILENAME_EXCED_RANGE ||
            cx_win_path_component_too_long((const wchar_t *)path);
        return 0;
    }
    *isMissingDirectory = 0;
    if (mode == 5) {
        LARGE_INTEGER zero;
        LARGE_INTEGER end;
        zero.QuadPart = 0;
        if (!SetFilePointerEx(opened, zero, &end, FILE_END)) {
            int error = (int)GetLastError();
            CloseHandle(opened);
            *nativeErrorCode = error;
            return 0;
        }
    }
    *handle = opened;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_close(void *handle, int *nativeErrorCode) {
    if (!CloseHandle((HANDLE)handle)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_length(
    void *handle, int64_t *length, int *nativeErrorCode) {
    LARGE_INTEGER value;
    if (!GetFileSizeEx((HANDLE)handle, &value)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *length = value.QuadPart;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_position(
    void *handle, int64_t *position, int *nativeErrorCode) {
    LARGE_INTEGER zero;
    LARGE_INTEGER value;
    zero.QuadPart = 0;
    if (!SetFilePointerEx((HANDLE)handle, zero, &value, FILE_CURRENT)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *position = value.QuadPart;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_seek(
    void *handle, int64_t offset, int origin, int64_t *position,
    int *nativeErrorCode) {
    LARGE_INTEGER move;
    LARGE_INTEGER value;
    DWORD method;
    if (origin == 0) method = FILE_BEGIN;
    else if (origin == 1) method = FILE_CURRENT;
    else if (origin == 2) method = FILE_END;
    else { *nativeErrorCode = (int)ERROR_INVALID_PARAMETER; return 0; }
    move.QuadPart = offset;
    if (!SetFilePointerEx((HANDLE)handle, move, &value, method)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *position = value.QuadPart;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_set_length(
    void *handle, int64_t length, int *nativeErrorCode) {
    LARGE_INTEGER zero;
    LARGE_INTEGER current;
    LARGE_INTEGER move;
    zero.QuadPart = 0;
    if (!SetFilePointerEx((HANDLE)handle, zero, &current, FILE_CURRENT)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    move.QuadPart = length;
    if (!SetFilePointerEx((HANDLE)handle, move, NULL, FILE_BEGIN) ||
        !SetEndOfFile((HANDLE)handle)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    if (current.QuadPart > length) current.QuadPart = length;
    if (!SetFilePointerEx((HANDLE)handle, current, NULL, FILE_BEGIN)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_flush(void *handle, int *nativeErrorCode) {
    if (!FlushFileBuffers((HANDLE)handle)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_read(
    void *handle, void *buffer, size_t count, size_t *readCount,
    int *nativeErrorCode) {
    DWORD bytesRead = 0;
    DWORD request = count > MAXDWORD ? MAXDWORD : (DWORD)count;
    if (!ReadFile((HANDLE)handle, buffer, request, &bytesRead, NULL)) {
        *nativeErrorCode = (int)GetLastError();
        return 0;
    }
    *readCount = (size_t)bytesRead;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_write(
    void *handle, const void *buffer, size_t count, int *nativeErrorCode) {
    const unsigned char *bytes = (const unsigned char *)buffer;
    size_t offset = 0;
    while (offset < count) {
        DWORD bytesWritten = 0;
        size_t remaining = count - offset;
        DWORD request = remaining > MAXDWORD ? MAXDWORD : (DWORD)remaining;
#if defined(CXCORE_TESTING)
        size_t shortWriteAmount;
        if (cx_io_test_take_file_stream_failure(
                CX_IO_TEST_FILE_STREAM_SHORT_WRITE, &shortWriteAmount) &&
            shortWriteAmount < request) {
            request = (DWORD)shortWriteAmount;
        }
#endif
        if (!WriteFile((HANDLE)handle, bytes + offset, request, &bytesWritten, NULL)) {
            *nativeErrorCode = (int)GetLastError();
            return 0;
        }
        if (bytesWritten == 0) {
            *nativeErrorCode = (int)ERROR_WRITE_FAULT;
            return 0;
        }
        offset += (size_t)bytesWritten;
    }
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_WIN
