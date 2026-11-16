#define _GNU_SOURCE
#include "../../../platform.h"
#ifdef CX_PLATFORM_LINUX

#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <string.h>
#include "../../../common/cxio.internal.h"

#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE (1u << 0)
#endif

int cx_platform_directory_exists(const void *path, int *nativeErrorCode) {
    struct stat status;
    if (stat((const char *)path, &status) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return S_ISDIR(status.st_mode) ? 1 : 0;
}

static int cx_platform_directory_create_one(const char *path, int *nativeErrorCode) {
    if (mkdir((const char *)path, 0777) == 0) {
        *nativeErrorCode = 0;
        return 1;
    }
    if (errno == EEXIST) {
        struct stat status;
        if (stat((const char *)path, &status) == 0 && S_ISDIR(status.st_mode)) {
            *nativeErrorCode = 0;
            return 1;
        }
        if (errno == 0) errno = EEXIST;
    }
    *nativeErrorCode = errno;
    return 0;
}

int cx_platform_directory_create(const void *path, int *nativeErrorCode) {
    const char *value = (const char *)path;
    size_t length = strlen(value);
    char *prefix = (char *)malloc(length + 1u);
    size_t index;
    int succeeded;
    if (prefix == NULL) {
        *nativeErrorCode = ENOMEM;
        return 0;
    }
    memcpy(prefix, value, length + 1u);
    for (index = 0; index < length; ++index) {
        if (prefix[index] != '/' || index == 0) continue;
        prefix[index] = '\0';
        succeeded = cx_platform_directory_create_one(prefix, nativeErrorCode);
        prefix[index] = '/';
        if (!succeeded) {
            free(prefix);
            return 0;
        }
    }
    succeeded = cx_platform_directory_create_one(prefix, nativeErrorCode);
    free(prefix);
    return succeeded;
}

static int cx_platform_directory_remove_tree(const char *path, int *nativeErrorCode) {
    DIR *directory = opendir(path);
    struct dirent *entry;
    if (directory == NULL) {
        *nativeErrorCode = errno;
        return 0;
    }
    while (1) {
        struct stat status;
        size_t pathLength;
        size_t nameLength;
        char *child;
        int succeeded;
        errno = 0;
        entry = readdir(directory);
        if (entry == NULL) {
            if (errno != 0) {
                *nativeErrorCode = errno;
                closedir(directory);
                return 0;
            }
            break;
        }
        if ((entry->d_name[0] == '.' && entry->d_name[1] == '\0') ||
            (entry->d_name[0] == '.' && entry->d_name[1] == '.' &&
             entry->d_name[2] == '\0')) continue;
        pathLength = strlen(path);
        nameLength = strlen(entry->d_name);
        if (pathLength > SIZE_MAX - nameLength - 2u) {
            *nativeErrorCode = ENOMEM;
            closedir(directory);
            return 0;
        }
        child = (char *)malloc(pathLength + nameLength + 2u);
        if (child == NULL) {
            *nativeErrorCode = ENOMEM;
            closedir(directory);
            return 0;
        }
        memcpy(child, path, pathLength);
        if (pathLength != 0 && path[pathLength - 1u] != '/')
            child[pathLength++] = '/';
        memcpy(child + pathLength, entry->d_name, nameLength + 1u);
        if (lstat(child, &status) != 0) {
            *nativeErrorCode = errno;
            free(child);
            closedir(directory);
            return 0;
        }
        if (S_ISDIR(status.st_mode) && !S_ISLNK(status.st_mode))
            succeeded = cx_platform_directory_remove_tree(child, nativeErrorCode);
        else
            succeeded = unlink(child) == 0;
        if (!succeeded) {
            if (S_ISDIR(status.st_mode) && !S_ISLNK(status.st_mode)) {
                /* The recursive call has already recorded its failure. */
            } else {
                *nativeErrorCode = errno;
            }
            free(child);
            closedir(directory);
            return 0;
        }
        free(child);
    }
    if (closedir(directory) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    if (rmdir(path) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_delete(
    const void *path, int recursive, int *nativeErrorCode) {
    if (recursive) {
        struct stat status;
        if (lstat((const char *)path, &status) != 0) {
            *nativeErrorCode = errno;
            return 0;
        }
        if (S_ISLNK(status.st_mode)) {
            if (unlink((const char *)path) != 0) {
                *nativeErrorCode = errno;
                return 0;
            }
            *nativeErrorCode = 0;
            return 1;
        }
        if (S_ISDIR(status.st_mode))
            return cx_platform_directory_remove_tree((const char *)path, nativeErrorCode);
    }
    if (rmdir((const char *)path) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_move(
    const void *source, const void *destination, int *nativeErrorCode,
    int *failedDestination) {
    struct stat sourceStatus;
    int error;
    *failedDestination = 0;
    if (syscall(SYS_renameat2, AT_FDCWD, (const char *)source, AT_FDCWD,
            (const char *)destination, RENAME_NOREPLACE) != 0) {
        error = errno;
        *nativeErrorCode = error;
        if (error == EEXIST || error == ENOTEMPTY) {
            *failedDestination = 1;
        } else if ((error == ENOENT || error == ENOTDIR) &&
            lstat((const char *)source, &sourceStatus) == 0) {
            *failedDestination = 1;
        }
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_get_current(
    void **result, size_t *resultLength, int *nativeErrorCode) {
    char *path = getcwd(NULL, 0);
    *result = NULL;
    *resultLength = 0;
    if (path == NULL) {
        *nativeErrorCode = errno;
        return 0;
    }
    *result = path;
    *resultLength = strlen(path);
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_directory_set_current(const void *path, int *nativeErrorCode) {
    if (chdir((const char *)path) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

typedef struct cx_linux_directory_enumerator {
    DIR *directory;
} cx_linux_directory_enumerator;

void *cx_platform_directory_enumerator_open(
    const void *path, int *nativeErrorCode) {
    cx_linux_directory_enumerator *enumerator;
    DIR *directory;
    errno = 0;
    directory = opendir((const char *)path);
    if (directory == NULL) {
        *nativeErrorCode = errno;
        return NULL;
    }
    enumerator = (cx_linux_directory_enumerator *)calloc(1, sizeof(*enumerator));
    if (enumerator == NULL) {
        *nativeErrorCode = ENOMEM;
        closedir(directory);
        return NULL;
    }
    enumerator->directory = directory;
    return enumerator;
}

int cx_platform_directory_enumerator_next(
    void *handle, void **name, size_t *nameLength, int *isDirectory,
    int *isLink, int *nativeErrorCode) {
    cx_linux_directory_enumerator *enumerator =
        (cx_linux_directory_enumerator *)handle;
    struct dirent *entry;
    if (enumerator == NULL) {
        *nativeErrorCode = EBADF;
        return -1;
    }
    for (;;) {
        struct stat status;
        size_t entryLength;
        errno = 0;
        entry = readdir(enumerator->directory);
        if (entry == NULL) {
            if (errno != 0) {
                *nativeErrorCode = errno;
                return -1;
            }
            return 0;
        }
        if ((entry->d_name[0] == '.' && entry->d_name[1] == '\0') ||
            (entry->d_name[0] == '.' && entry->d_name[1] == '.' &&
             entry->d_name[2] == '\0')) {
            continue;
        }
        if (fstatat(dirfd(enumerator->directory), entry->d_name, &status,
                AT_SYMLINK_NOFOLLOW) != 0) {
            int error = errno;
            if (error == ENOENT) continue;
            *nativeErrorCode = error;
            return -1;
        }
        entryLength = strlen(entry->d_name);
        *name = malloc(entryLength == 0 ? 1u : entryLength);
        if (*name == NULL) {
            *nativeErrorCode = ENOMEM;
            return -1;
        }
        if (entryLength != 0) memcpy(*name, entry->d_name, entryLength);
        *nameLength = entryLength;
        *isLink = S_ISLNK(status.st_mode) ? 1 : 0;
        *isDirectory = S_ISDIR(status.st_mode) ? 1 : 0;
        if (*isLink) {
            struct stat targetStatus;
            if (fstatat(dirfd(enumerator->directory), entry->d_name,
                    &targetStatus, 0) == 0 && S_ISDIR(targetStatus.st_mode)) {
                *isDirectory = 1;
            }
        }
        return 1;
    }
}

int cx_platform_directory_enumerator_close(
    void *handle, int *nativeErrorCode) {
    cx_linux_directory_enumerator *enumerator =
        (cx_linux_directory_enumerator *)handle;
    int result = 0;
    if (enumerator == NULL) return 1;
    if (closedir(enumerator->directory) != 0) {
        *nativeErrorCode = errno;
        result = 0;
    } else {
        result = 1;
    }
    free(enumerator);
    return result;
}

static int64_t cx_linux_stat_time_ms(time_t seconds, long nanoseconds) {
    const int64_t unixEpochMilliseconds = INT64_C(62135596800000);
    return unixEpochMilliseconds + (int64_t)seconds * INT64_C(1000) +
        (int64_t)(nanoseconds / 1000000);
}

int cx_platform_file_system_info(
    const void *path, int directoryKind, uint32_t *attributes, uint64_t *length,
    int64_t *creationTimeMs, int64_t *lastAccessTimeMs,
    int64_t *lastWriteTimeMs, int *nativeErrorCode) {
    const char *nativePath = (const char *)path;
    const char *name = strrchr(nativePath, '/');
    struct stat entryStatus;
    struct stat targetStatus;
    if (name == NULL) name = nativePath;
    else name += 1;
    if (lstat(nativePath, &entryStatus) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    if (stat(nativePath, &targetStatus) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    if ((directoryKind && !S_ISDIR(targetStatus.st_mode)) ||
        (!directoryKind && !S_ISREG(targetStatus.st_mode))) {
        return 0;
    }
    *attributes = 0;
    if ((targetStatus.st_mode & S_IWUSR) == 0)
        *attributes |= 1u;
    if (name[0] == '.' && name[1] != '\0') *attributes |= 2u;
    if (S_ISDIR(targetStatus.st_mode)) *attributes |= 16u;
    else if (S_ISREG(targetStatus.st_mode)) *attributes |= 128u;
    if (S_ISLNK(entryStatus.st_mode)) *attributes |= 1024u;
    *length = S_ISREG(targetStatus.st_mode) ? (uint64_t)targetStatus.st_size : 0u;
    *creationTimeMs = cx_linux_stat_time_ms(
        targetStatus.st_ctim.tv_sec, targetStatus.st_ctim.tv_nsec);
    *lastAccessTimeMs = cx_linux_stat_time_ms(
        targetStatus.st_atim.tv_sec, targetStatus.st_atim.tv_nsec);
    *lastWriteTimeMs = cx_linux_stat_time_ms(
        targetStatus.st_mtim.tv_sec, targetStatus.st_mtim.tv_nsec);
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_system_set_time(
    const void *path, int directoryKind, int timeKind, int64_t milliseconds,
    int *nativeErrorCode) {
    struct stat status;
    struct timespec times[2];
    const int64_t unixEpochMilliseconds = INT64_C(62135596800000);
    int64_t unixMilliseconds = milliseconds - unixEpochMilliseconds;
    int64_t seconds = unixMilliseconds / INT64_C(1000);
    int64_t remainder = unixMilliseconds % INT64_C(1000);
    if (remainder < 0) {
        seconds -= 1;
        remainder += 1000;
    }
    if (stat((const char *)path, &status) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    if ((directoryKind && !S_ISDIR(status.st_mode)) ||
        (!directoryKind && !S_ISREG(status.st_mode))) {
        *nativeErrorCode = ENOENT;
        return 0;
    }
    if (timeKind == 0) {
        times[0].tv_sec = (time_t)seconds;
        times[0].tv_nsec = (long)(remainder * 1000000);
        times[1].tv_sec = 0;
        times[1].tv_nsec = UTIME_OMIT;
    } else {
        times[0].tv_sec = 0;
        times[0].tv_nsec = UTIME_OMIT;
        times[1].tv_sec = (time_t)seconds;
        times[1].tv_nsec = (long)(remainder * 1000000);
    }
    if (utimensat(AT_FDCWD, (const char *)path, times, 0) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

int cx_platform_file_system_set_read_only(
    const void *path, int directoryKind, int readOnly,
    int *nativeErrorCode) {
    const char *nativePath = (const char *)path;
    struct stat entryStatus;
    struct stat targetStatus;
    mode_t mode;
    if (lstat(nativePath, &entryStatus) != 0 || stat(nativePath, &targetStatus) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    if ((directoryKind && !S_ISDIR(targetStatus.st_mode)) ||
        (!directoryKind && !S_ISREG(targetStatus.st_mode))) {
        *nativeErrorCode = ENOENT;
        return 0;
    }
    if (S_ISLNK(entryStatus.st_mode)) {
        *nativeErrorCode = ENOTSUP;
        return 0;
    }
    mode = targetStatus.st_mode;
    if (readOnly) mode &= ~(mode_t)S_IWUSR;
    else mode |= S_IWUSR;
    if (chmod(nativePath, mode) != 0) {
        *nativeErrorCode = errno;
        return 0;
    }
    *nativeErrorCode = 0;
    return 1;
}

#endif // CX_PLATFORM_LINUX
