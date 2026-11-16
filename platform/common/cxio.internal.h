#ifndef __CXCORE_IO_INTERNAL_H__
#define __CXCORE_IO_INTERNAL_H__

#include "../../include/cxtypes.h"
#include <stddef.h>
#include <stdint.h>

/* Platform path data is UTF-16 code units on Windows and bytes on Linux. */
int cx_platform_io_full_path(
    const void *path, size_t pathLength, const void *basePath,
    size_t basePathLength, void **result, size_t *resultLength,
    int *nativeErrorCode);
int cx_platform_io_temp_path(
    void **result, size_t *resultLength, int *nativeErrorCode);
int cx_platform_io_temp_file(
    void **result, size_t *resultLength, int *nativeErrorCode);

int cx_platform_file_exists(const void *path, int *nativeErrorCode);
int cx_platform_file_delete(const void *path, int *nativeErrorCode);
int cx_platform_file_copy(
    const void *source, const void *destination, int overwrite,
    int *nativeErrorCode, int *failedDestination, int *isMissingDirectory);
int cx_platform_file_move(const void *source, const void *destination,
    int *nativeErrorCode, int *failedDestination, int *isMissingDirectory);

int cx_platform_directory_exists(const void *path, int *nativeErrorCode);
int cx_platform_directory_create(const void *path, int *nativeErrorCode);
int cx_platform_directory_delete(
    const void *path, int recursive, int *nativeErrorCode);
int cx_platform_directory_move(
    const void *source, const void *destination, int *nativeErrorCode,
    int *failedDestination);
int cx_platform_directory_get_current(
    void **result, size_t *resultLength, int *nativeErrorCode);
int cx_platform_directory_set_current(const void *path, int *nativeErrorCode);
void *cx_platform_directory_enumerator_open(
    const void *path, int *nativeErrorCode);
int cx_platform_directory_enumerator_next(
    void *handle, void **name, size_t *nameLength, int *isDirectory,
    int *isLink, int *nativeErrorCode);
int cx_platform_directory_enumerator_close(
    void *handle, int *nativeErrorCode);
int cx_platform_file_system_info(
    const void *path, int directoryKind, uint32_t *attributes, uint64_t *length,
    int64_t *creationTimeMs, int64_t *lastAccessTimeMs,
    int64_t *lastWriteTimeMs, int *nativeErrorCode);
int cx_platform_file_system_set_time(
    const void *path, int directoryKind, int timeKind, int64_t milliseconds,
    int *nativeErrorCode);
int cx_platform_file_system_set_read_only(
    const void *path, int directoryKind, int readOnly,
    int *nativeErrorCode);

int cx_platform_file_stream_open(
    const void *path, int mode, int access, int share, void **handle,
    int *nativeErrorCode, int *isMissingDirectory, int *isPathTooLong);
int cx_platform_file_stream_close(void *handle, int *nativeErrorCode);
int cx_platform_file_stream_length(
    void *handle, int64_t *length, int *nativeErrorCode);
int cx_platform_file_stream_position(
    void *handle, int64_t *position, int *nativeErrorCode);
int cx_platform_file_stream_seek(
    void *handle, int64_t offset, int origin, int64_t *position,
    int *nativeErrorCode);
int cx_platform_file_stream_set_length(
    void *handle, int64_t length, int *nativeErrorCode);
int cx_platform_file_stream_flush(void *handle, int *nativeErrorCode);
int cx_platform_file_stream_read(
    void *handle, void *buffer, size_t count, size_t *readCount,
    int *nativeErrorCode);
int cx_platform_file_stream_write(
    void *handle, const void *buffer, size_t count, int *nativeErrorCode);

#if defined(CXCORE_TESTING)
enum {
    CX_IO_TEST_FILE_STREAM_OPEN_FAIL_AFTER_ACQUIRE = 1,
    CX_IO_TEST_FILE_STREAM_SHORT_READ = 2,
    CX_IO_TEST_FILE_STREAM_INTERRUPTED = 3,
    CX_IO_TEST_FILE_STREAM_DISK_FULL_AFTER_WRITE = 4,
    CX_IO_TEST_FILE_STREAM_FLUSH_FAIL = 5,
    CX_IO_TEST_FILE_STREAM_CLOSE_FAIL = 6,
    CX_IO_TEST_FILE_STREAM_SHORT_WRITE = 7,
    CX_IO_TEST_FILE_STREAM_ACCESS_DENIED = 8
};
CX_API void cx_io_test_inject_file_stream_failure(int mode, size_t amount);
CX_API int cx_io_test_take_file_stream_failure(int mode, size_t *amount);
#endif

#endif
