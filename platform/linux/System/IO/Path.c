#include "../../../platform.h"
#ifdef CX_PLATFORM_LINUX

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../../../common/cxio.internal.h"

static int cx_linux_join_absolute(
    const char *path, size_t pathLength, const char *base, size_t baseLength,
    char **joined, size_t *joinedLength) {
    size_t length;
    char *value;
    if (pathLength != 0 && path[0] == '/') {
        length = pathLength;
        value = (char *)malloc(length + 1u);
        if (value == NULL) return 0;
        memcpy(value, path, length);
    } else {
        size_t separatorLength = baseLength != 0 && base[baseLength - 1] != '/' ? 1u : 0u;
        if (baseLength > SIZE_MAX - pathLength - separatorLength - 1u) {
            errno = ENOMEM;
            return 0;
        }
        length = baseLength + separatorLength + pathLength;
        value = (char *)malloc(length + 1u);
        if (value == NULL) return 0;
        memcpy(value, base, baseLength);
        if (separatorLength != 0) value[baseLength] = '/';
        if (pathLength != 0)
            memcpy(value + baseLength + separatorLength, path, pathLength);
    }
    value[length] = '\0';
    *joined = value;
    *joinedLength = length;
    return 1;
}

static int cx_linux_normalize(
    const char *input, size_t inputLength, char **result, size_t *resultLength) {
    char *output = (char *)malloc(inputLength + 2u);
    size_t inputIndex = 0;
    size_t outputLength = 1;
    if (output == NULL) return 0;
    output[0] = '/';
    while (inputIndex < inputLength) {
        size_t start;
        size_t componentLength;
        while (inputIndex < inputLength && input[inputIndex] == '/') ++inputIndex;
        if (inputIndex == inputLength) break;
        start = inputIndex;
        while (inputIndex < inputLength && input[inputIndex] != '/') ++inputIndex;
        componentLength = inputIndex - start;
        if (componentLength == 1 && input[start] == '.') continue;
        if (componentLength == 2 && input[start] == '.' && input[start + 1] == '.') {
            if (outputLength > 1) {
                while (outputLength > 1 && output[outputLength - 1] != '/') --outputLength;
                if (outputLength > 1) --outputLength;
            }
            continue;
        }
        if (outputLength > 1) output[outputLength++] = '/';
        memcpy(output + outputLength, input + start, componentLength);
        outputLength += componentLength;
    }
    output[outputLength] = '\0';
    *result = output;
    *resultLength = outputLength;
    return 1;
}

int cx_platform_io_full_path(
    const void *pathValue, size_t pathLength, const void *baseValue,
    size_t basePathLength, void **result, size_t *resultLength,
    int *nativeErrorCode) {
    const char *path = (const char *)pathValue;
    const char *base = (const char *)baseValue;
    char *cwd = NULL;
    char *joined = NULL;
    char *normalized = NULL;
    size_t cwdLength = 0;
    size_t joinedLength = 0;
    int success = 0;

    *result = NULL;
    *resultLength = 0;
    *nativeErrorCode = 0;
    if (base == NULL && (pathLength == 0 || path[0] != '/')) {
        cwd = getcwd(NULL, 0);
        if (cwd == NULL) {
            *nativeErrorCode = errno;
            return 0;
        }
        cwdLength = strlen(cwd);
        base = cwd;
        basePathLength = cwdLength;
    }
    if (base != NULL && (basePathLength == 0 || base[0] != '/')) {
        free(cwd);
        *nativeErrorCode = EINVAL;
        return 0;
    }
    if (!cx_linux_join_absolute(path, pathLength, base, basePathLength,
                                &joined, &joinedLength)) {
        *nativeErrorCode = errno == 0 ? ENOMEM : errno;
        free(cwd);
        return 0;
    }
    success = cx_linux_normalize(joined, joinedLength, &normalized, resultLength);
    if (!success) *nativeErrorCode = errno == 0 ? ENOMEM : errno;
    free(cwd);
    free(joined);
    if (!success) return 0;
    *result = normalized;
    return 1;
}

static char *cx_linux_temp_dir(size_t *length) {
    const char *environment = getenv("TMPDIR");
    const char *source = environment != NULL && environment[0] != '\0'
        ? environment : "/tmp";
    size_t sourceLength = strlen(source);
    int addSeparator = source[sourceLength - 1] != '/';
    char *copy = (char *)malloc(sourceLength + (size_t)addSeparator + 1u);
    if (copy == NULL) return NULL;
    memcpy(copy, source, sourceLength);
    if (addSeparator) copy[sourceLength] = '/';
    *length = sourceLength + (size_t)addSeparator;
    copy[*length] = '\0';
    return copy;
}

int cx_platform_io_temp_path(
    void **result, size_t *resultLength, int *nativeErrorCode) {
    char *path;
    *result = NULL;
    *resultLength = 0;
    *nativeErrorCode = 0;
    path = cx_linux_temp_dir(resultLength);
    if (path == NULL) {
        *nativeErrorCode = errno == 0 ? ENOMEM : errno;
        return 0;
    }
    *result = path;
    return 1;
}

int cx_platform_io_temp_file(
    void **result, size_t *resultLength, int *nativeErrorCode) {
    size_t directoryLength;
    char *directory = cx_linux_temp_dir(&directoryLength);
    char *path;
    size_t pathLength;
    int descriptor;
    int error;
    *result = NULL;
    *resultLength = 0;
    *nativeErrorCode = 0;
    if (directory == NULL) {
        *nativeErrorCode = errno == 0 ? ENOMEM : errno;
        return 0;
    }
    if (directoryLength > SIZE_MAX - sizeof("cx-XXXXXX")) {
        free(directory);
        *nativeErrorCode = ENAMETOOLONG;
        return 0;
    }
    pathLength = directoryLength + sizeof("cx-XXXXXX") - 1u;
    path = (char *)malloc(pathLength + 1u);
    if (path == NULL) {
        free(directory);
        *nativeErrorCode = ENOMEM;
        return 0;
    }
    memcpy(path, directory, directoryLength);
    memcpy(path + directoryLength, "cx-XXXXXX", sizeof("cx-XXXXXX"));
    free(directory);
    descriptor = mkstemp(path);
    if (descriptor < 0) {
        error = errno;
        free(path);
        *nativeErrorCode = error;
        return 0;
    }
    if (fcntl(descriptor, F_SETFD, FD_CLOEXEC) < 0) {
        error = errno;
        close(descriptor);
        unlink(path);
        free(path);
        *nativeErrorCode = error;
        return 0;
    }
    if (close(descriptor) < 0) {
        error = errno;
        unlink(path);
        free(path);
        *nativeErrorCode = error;
        return 0;
    }
    *result = path;
    *resultLength = pathLength;
    return 1;
}

#endif // CX_PLATFORM_LINUX
