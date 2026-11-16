#define _GNU_SOURCE
#include "../../../platform.h"
#ifdef CX_PLATFORM_LINUX

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "../../../common/cxio.internal.h"

#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE (1u << 0)
#endif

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
    if (stat(parent, &status) == 0) result = !S_ISDIR(status.st_mode);
    else result = errno == ENOENT || errno == ENOTDIR;
    free(parent);
    return result;
}

int cx_platform_file_exists(const void *path, int *nativeErrorCode) {
    struct stat status;
    if (stat((const char *)path, &status) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return S_ISREG(status.st_mode) ? 1 : 0;
}

int cx_platform_file_delete(const void *path, int *nativeErrorCode) {
    if (unlink((const char *)path) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_copy(
    const void *source, const void *destination, int overwrite,
    int *nativeErrorCode, int *failedDestination, int *isMissingDirectory) {
    int input = -1;
    int output = -1;
    int createdDestination = 0;
    int error = 0;
    struct stat status;
    char buffer[32768];
    ssize_t count;
    *failedDestination = 0;
    *isMissingDirectory = 0;
    input = open((const char *)source, O_RDONLY | O_CLOEXEC);
    if (input < 0) {
        *nativeErrorCode = errno;
        *isMissingDirectory = errno == ENOENT &&
            cx_linux_parent_missing((const char *)source);
        return 0;
    }
    if (fstat(input, &status) != 0) { error = errno; goto failed; }
    if (overwrite) {
        struct stat destinationStatus;
        if (stat((const char *)destination, &destinationStatus) == 0 &&
            status.st_dev == destinationStatus.st_dev &&
            status.st_ino == destinationStatus.st_ino) {
            error = EINVAL;
            goto failed;
        }
    }
    output = open((const char *)destination,
        O_WRONLY | O_CREAT | O_CLOEXEC | (overwrite ? O_TRUNC : O_EXCL),
        status.st_mode & 0777);
    if (output < 0) {
        error = errno;
        *failedDestination = 1;
        *isMissingDirectory = error == ENOENT &&
            cx_linux_parent_missing((const char *)destination);
        goto failed;
    }
    createdDestination = overwrite ? 0 : 1;
    while ((count = read(input, buffer, sizeof(buffer))) != 0) {
        ssize_t offset = 0;
        if (count < 0) {
            if (errno == EINTR) continue;
            error = errno;
            *failedDestination = 0;
            goto failed;
        }
        while (offset < count) {
            ssize_t written = write(output, buffer + offset, (size_t)(count - offset));
            if (written < 0) {
                if (errno == EINTR) continue;
                error = errno;
                *failedDestination = 1;
                goto failed;
            }
            if (written == 0) {
                error = EIO;
                *failedDestination = 1;
                goto failed;
            }
            offset += written;
        }
    }
    if (close(output) != 0) {
        output = -1;
        error = errno;
        *failedDestination = 1;
        goto failed;
    }
    output = -1;
    if (close(input) != 0) {
        input = -1;
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;

failed:
    if (output >= 0) close(output);
    if (input >= 0) close(input);
    if (createdDestination) unlink((const char *)destination);
    *nativeErrorCode = error;
    return 0;
}

int cx_platform_file_move(
    const void *source, const void *destination, int *nativeErrorCode,
    int *failedDestination, int *isMissingDirectory) {
    struct stat sourceStatus;
    int error;
    *failedDestination = 0;
    *isMissingDirectory = 0;
    if (syscall(SYS_renameat2, AT_FDCWD, (const char *)source, AT_FDCWD,
            (const char *)destination, RENAME_NOREPLACE) != 0) {
        error = errno;
        *nativeErrorCode = error;
        if (error == EEXIST || error == ENOTEMPTY)
            *failedDestination = 1;
        if ((error == ENOENT || error == ENOTDIR) &&
            lstat((const char *)source, &sourceStatus) == 0) {
            *failedDestination = 1;
            *isMissingDirectory = error == ENOTDIR ||
                cx_linux_parent_missing((const char *)destination);
        } else if (error == ENOENT || error == ENOTDIR) {
            *isMissingDirectory = error == ENOTDIR ||
                cx_linux_parent_missing((const char *)source);
        }
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_LINUX
