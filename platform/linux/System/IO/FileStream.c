#define _GNU_SOURCE
#include "../../../platform.h"
#ifdef CX_PLATFORM_LINUX

#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../../../common/cxio.internal.h"

static int cx_linux_file_descriptor(void *handle) {
    return (int)((intptr_t)handle - 1);
}

static int cx_linux_parent_missing(const char *path) {
    char *parent = strdup(path);
    char *separator;
    struct stat status;
    int result;
    if (parent == NULL) return 0;
    separator = strrchr(parent, '/');
    if (separator == NULL) {
        free(parent);
        return 0;
    }
    if (separator == parent) separator[1] = '\0';
    else *separator = '\0';
    if (stat(parent, &status) == 0) {
        result = !S_ISDIR(status.st_mode);
    } else {
        result = errno == ENOENT || errno == ENOTDIR;
    }
    free(parent);
    return result;
}

int cx_platform_file_stream_open(
    const void *path, int mode, int access, int share, void **handle,
    int *nativeErrorCode, int *isMissingDirectory, int *isPathTooLong) {
    int flags;
    int descriptor;
    int lockMode;
    *isPathTooLong = 0;
    if (mode < 0 || mode > 5 || access < 0 || access > 2 ||
        share < 0 || (share & ~7) != 0) {
        *nativeErrorCode = EINVAL;
        return 0;
    }
    if ((mode == 1 || mode == 4) && access == 0) {
        *nativeErrorCode = EINVAL;
        return 0;
    }
    if (mode == 5 && access != 1) {
        *nativeErrorCode = EINVAL;
        return 0;
    }
    if (access == 0) flags = O_RDONLY;
    else if (access == 1) flags = O_WRONLY;
    else flags = O_RDWR;
    switch (mode) {
    case 0: flags |= O_CREAT | O_EXCL; break;
    case 1: flags |= O_CREAT | O_TRUNC; break;
    case 2: break;
    case 3: flags |= O_CREAT; break;
    case 4: flags |= O_TRUNC; break;
    default: flags |= O_CREAT | O_APPEND; break;
    }
    descriptor = open((const char *)path, flags | O_CLOEXEC, 0666);
    if (descriptor < 0) {
        *nativeErrorCode = errno;
        *isMissingDirectory = errno == ENOENT &&
            cx_linux_parent_missing((const char *)path);
        return 0;
    }
    *isMissingDirectory = 0;
    if (share == 0) {
        lockMode = LOCK_EX;
    } else if (share == 1 && access == 0) {
        lockMode = LOCK_SH;
    } else {
        close(descriptor);
        *nativeErrorCode = ENOTSUP;
        return 0;
    }
    if (flock(descriptor, lockMode | LOCK_NB) != 0) {
        int error = errno;
        close(descriptor);
        *nativeErrorCode = error;
        return 0;
    }
    if (mode == 5 && lseek(descriptor, 0, SEEK_END) == (off_t)-1) {
        int error = errno;
        close(descriptor);
        *nativeErrorCode = error;
        return 0;
    }
    *handle = (void *)(intptr_t)(descriptor + 1);
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_close(void *handle, int *nativeErrorCode) {
    if (close(cx_linux_file_descriptor(handle)) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_length(
    void *handle, int64_t *length, int *nativeErrorCode) {
    struct stat status;
    if (fstat(cx_linux_file_descriptor(handle), &status) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *length = (int64_t)status.st_size;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_position(
    void *handle, int64_t *position, int *nativeErrorCode) {
    off_t result = lseek(cx_linux_file_descriptor(handle), 0, SEEK_CUR);
    if (result == (off_t)-1) {
        *nativeErrorCode = errno;
        return 0;
    }
    *position = (int64_t)result;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_seek(
    void *handle, int64_t offset, int origin, int64_t *position,
    int *nativeErrorCode) {
    static const int origins[] = { SEEK_SET, SEEK_CUR, SEEK_END };
    off_t result;
    if (origin < 0 || origin > 2) {
        *nativeErrorCode = EINVAL;
        return 0;
    }
    if ((int64_t)(off_t)offset != offset) {
        *nativeErrorCode = EOVERFLOW;
        return 0;
    }
    result = lseek(cx_linux_file_descriptor(handle), (off_t)offset, origins[origin]);
    if (result == (off_t)-1) {
        *nativeErrorCode = errno;
        return 0;
    }
    *position = (int64_t)result;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_set_length(
    void *handle, int64_t length, int *nativeErrorCode) {
    int descriptor = cx_linux_file_descriptor(handle);
    off_t current = lseek(descriptor, 0, SEEK_CUR);
    if (current == (off_t)-1) {
        *nativeErrorCode = errno;
        return 0;
    }
    if ((int64_t)(off_t)length != length) {
        *nativeErrorCode = EOVERFLOW;
        return 0;
    }
    if (ftruncate(descriptor, (off_t)length) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    if (current > (off_t)length && lseek(descriptor, (off_t)length, SEEK_SET) == (off_t)-1) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_flush(void *handle, int *nativeErrorCode) {
    if (fsync(cx_linux_file_descriptor(handle)) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_read(
    void *handle, void *buffer, size_t count, size_t *readCount,
    int *nativeErrorCode) {
    ssize_t result;
    do {
#if defined(CXCORE_TESTING)
        size_t ignored;
        if (cx_io_test_take_file_stream_failure(
                CX_IO_TEST_FILE_STREAM_INTERRUPTED, &ignored)) {
            errno = EINTR;
            result = -1;
        } else
#endif
        result = read(cx_linux_file_descriptor(handle), buffer, count);
    } while (result < 0 && errno == EINTR);
    if (result < 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *readCount = (size_t)result;
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_stream_write(
    void *handle, const void *buffer, size_t count, int *nativeErrorCode) {
    const unsigned char *bytes = (const unsigned char *)buffer;
    size_t offset = 0;
    while (offset < count) {
#if defined(CXCORE_TESTING)
        size_t ignored;
        ssize_t result;
        size_t request = count - offset;
        size_t shortWriteAmount;
        if (cx_io_test_take_file_stream_failure(
                CX_IO_TEST_FILE_STREAM_SHORT_WRITE, &shortWriteAmount) &&
            shortWriteAmount < request) {
            request = shortWriteAmount;
        }
        if (cx_io_test_take_file_stream_failure(
                CX_IO_TEST_FILE_STREAM_INTERRUPTED, &ignored)) {
            errno = EINTR;
            result = -1;
        } else
            result = write(cx_linux_file_descriptor(handle), bytes + offset,
                request);
#else
        ssize_t result = write(cx_linux_file_descriptor(handle), bytes + offset,
            count - offset);
#endif
        if (result < 0) {
            if (errno == EINTR) continue;
            *nativeErrorCode = errno;
            return 0;
        }
        if (result == 0) {
            *nativeErrorCode = EIO;
            return 0;
        }
        offset += (size_t)result;
    }
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_LINUX
