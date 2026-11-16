#if !defined(_WIN32)
#define _GNU_SOURCE
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dirent.h>
#include <time.h>
#endif

#include "../src/.obj/cxcore.h"
#include "cxruntime.h"
#include "../platform/common/cxgc.h"

static double now_seconds(void) {
#if defined(_WIN32)
    LARGE_INTEGER counter;
    static double frequency;
    LARGE_INTEGER value;
    if (frequency == 0.0) {
        QueryPerformanceFrequency(&value);
        frequency = (double)value.QuadPart;
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / frequency;
#else
    struct timespec value;
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0) return 0.0;
    return (double)value.tv_sec + (double)value.tv_nsec / 1000000000.0;
#endif
}

static size_t open_handle_count(void) {
#if defined(_WIN32)
    DWORD count = 0;
    if (!GetProcessHandleCount(GetCurrentProcess(), &count)) return SIZE_MAX;
    return (size_t)count;
#else
    DIR *directory = opendir("/proc/self/fd");
    struct dirent *entry;
    size_t count = 0;
    if (directory == NULL) return SIZE_MAX;
    while ((entry = readdir(directory)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 &&
            strcmp(entry->d_name, "..") != 0) ++count;
    }
    closedir(directory);
    return count - 1u; /* Exclude the descriptor used to read /proc/self/fd. */
#endif
}

static int parse_positive(const char *text, size_t *value) {
    char *end = NULL;
    unsigned long long parsed = strtoull(text, &end, 10);
    if (text[0] == '\0' || end == text || *end != '\0' || parsed == 0 ||
        parsed > UINT32_MAX) return 0;
    *value = (size_t)parsed;
    return 1;
}

static void print_sample(
    const char *name, size_t bytes, size_t calls, double elapsed,
    size_t allocations, size_t allocation_bytes, size_t gc_delta,
    size_t handles_before, size_t handles_after) {
    double megabytes = (double)bytes / (1024.0 * 1024.0);
    double seconds = elapsed > 0.0 ? elapsed : 1.0e-9;
    printf("%s,%zu,%zu,%.6f,%.3f,%zu,%zu,%zu,%zu,%zu\n",
        name, bytes, calls, elapsed * 1000.0, megabytes / seconds,
        allocations, allocation_bytes, gc_delta,
        handles_before, handles_after);
}

static void run_file_stream_case(
    struct cxcore_System_String *path,
    struct cxcore_System_Collections_Array *buffer,
    size_t bytes, size_t chunk, int report) {
    size_t remaining = bytes;
    size_t calls = 0;
    size_t handles_before = open_handle_count();
    size_t allocation_count_before = cx_memory_benchmark_allocation_count_get();
    size_t allocation_bytes_before = cx_memory_benchmark_allocation_bytes_get();
    size_t gc_before = cx_memory_benchmark_collection_count_get();
    size_t allocation_count_after;
    size_t allocation_bytes_after;
    size_t gc_after;
    double start;
    double elapsed;
    struct cxcore_System_IO_FileStream *stream =
        cxcore_System_IO_File_Create(path);
    start = now_seconds();
    while (remaining != 0) {
        size_t amount = remaining < chunk ? remaining : chunk;
        if (chunk == 1u) {
            cxcore_System_IO_FileStream_WriteByte(stream,
                ((cx_byte *)buffer->_data)[bytes - remaining]);
        } else {
            cxcore_System_IO_FileStream_Write(stream, buffer,
                (cx_uint)(bytes - remaining), (cx_uint)amount);
        }
        remaining -= amount;
        ++calls;
    }
    cxcore_System_IO_FileStream_Flush(stream);
    elapsed = now_seconds() - start;
    cxcore_System_IO_FileStream_Dispose(stream);
    allocation_count_after = cx_memory_benchmark_allocation_count_get();
    allocation_bytes_after = cx_memory_benchmark_allocation_bytes_get();
    gc_after = cx_memory_benchmark_collection_count_get();
    if (report) {
        print_sample(chunk == 1 ? "file_stream_write_byte" :
            (chunk == bytes ? "write_whole_buffer" : "write_chunked"),
            bytes, calls, elapsed,
            allocation_count_after - allocation_count_before,
            allocation_bytes_after - allocation_bytes_before, gc_after - gc_before,
            handles_before, open_handle_count());
    }
}

static void run_text_writer_case(
    struct cxcore_System_String *path, size_t bytes, int report) {
    size_t handles_before = open_handle_count();
    size_t allocation_count_before = cx_memory_benchmark_allocation_count_get();
    size_t allocation_bytes_before = cx_memory_benchmark_allocation_bytes_get();
    size_t gc_before = cx_memory_benchmark_collection_count_get();
    size_t allocation_count_after;
    size_t allocation_bytes_after;
    size_t gc_after;
    size_t index;
    size_t calls = 0;
    double start;
    double elapsed;
    struct cxcore_System_IO_FileStream *stream =
        cxcore_System_IO_File_Create(path);
    struct cxcore_System_IO_StreamWriter *writer =
        (struct cxcore_System_IO_StreamWriter *)cxcore_System_Memory_Alloc(
            (cx_uint)sizeof(*writer));
    cxcore_System_IO_StreamWriter___constructor__2(
        writer, (struct cxcore_System_IO_Stream *)stream, CX_TRUE);
    start = now_seconds();
    for (index = 0; index < bytes; ++index) {
        cxcore_System_IO_StreamWriter_Write(writer, (cx_char)'x');
        if ((index + 1u) % 4096u == 0) ++calls;
    }
    if (bytes % 4096u != 0) ++calls;
    cxcore_System_IO_StreamWriter_Flush(writer);
    elapsed = now_seconds() - start;
    cxcore_System_IO_StreamWriter_Dispose(writer);
    cxcore_System_IO_FileStream_Dispose(stream);
    allocation_count_after = cx_memory_benchmark_allocation_count_get();
    allocation_bytes_after = cx_memory_benchmark_allocation_bytes_get();
    gc_after = cx_memory_benchmark_collection_count_get();
    if (report) {
        print_sample("stream_writer_char_buffered", bytes, calls, elapsed,
            allocation_count_after - allocation_count_before,
            allocation_bytes_after - allocation_bytes_before,
            gc_after - gc_before, handles_before, open_handle_count());
    }
}

static void run_file_stream_read_case(
    struct cxcore_System_String *path,
    struct cxcore_System_Collections_Array *buffer,
    size_t bytes, size_t chunk, int report) {
    struct cxcore_System_IO_FileStream *stream;
    size_t remaining = bytes;
    size_t calls = 0;
    size_t handles_before = open_handle_count();
    size_t allocation_count_before = cx_memory_benchmark_allocation_count_get();
    size_t allocation_bytes_before = cx_memory_benchmark_allocation_bytes_get();
    size_t gc_before = cx_memory_benchmark_collection_count_get();
    size_t allocation_count_after;
    size_t allocation_bytes_after;
    size_t gc_after;
    double start;
    double elapsed;
    stream = cxcore_System_IO_File_OpenRead(path);
    start = now_seconds();
    while (remaining != 0) {
        size_t request = remaining < chunk ? remaining : chunk;
        cx_int read = cxcore_System_IO_FileStream_Read(stream, buffer, 0u,
            (cx_uint)request);
        if (read <= 0) break;
        remaining -= (size_t)read;
        ++calls;
    }
    elapsed = now_seconds() - start;
    allocation_count_after = cx_memory_benchmark_allocation_count_get();
    allocation_bytes_after = cx_memory_benchmark_allocation_bytes_get();
    gc_after = cx_memory_benchmark_collection_count_get();
    cxcore_System_IO_FileStream_Dispose(stream);
    if (report) {
        print_sample(chunk == bytes ? "read_whole_buffer" : "read_chunked",
            bytes - remaining, calls, elapsed,
            allocation_count_after - allocation_count_before,
            allocation_bytes_after - allocation_bytes_before,
            gc_after - gc_before, handles_before, open_handle_count());
    }
}

static void run_io_size(
    struct cxcore_System_String *path, size_t bytes, size_t samples) {
    static const size_t warmupCount = 2u;
    size_t index;
    size_t chunk = bytes <= 4096u ? (bytes + 7u) / 8u : 4096u;
    struct cxcore_System_Collections_Array *buffer =
        cx_array_new((cx_uint)bytes, (cx_uint)sizeof(cx_byte));
    cx_byte *data = (cx_byte *)buffer->_data;
    for (index = 0; index < bytes; ++index)
        data[index] = (cx_byte)(index & 0xffu);

    for (index = 0; index < warmupCount; ++index) {
        if (bytes <= 4096u)
            run_file_stream_case(path, buffer, bytes, 1u, 0);
        run_file_stream_case(path, buffer, bytes, chunk, 0);
        run_file_stream_case(path, buffer, bytes, bytes, 0);
        if (bytes <= 1048576u)
            run_text_writer_case(path, bytes, 0);
        run_file_stream_read_case(path, buffer, bytes, chunk, 0);
        run_file_stream_read_case(path, buffer, bytes, bytes, 0);
    }

    for (index = 0; index < samples; ++index) {
        if (bytes <= 4096u)
            run_file_stream_case(path, buffer, bytes, 1u, 1);
        run_file_stream_case(path, buffer, bytes, chunk, 1);
        run_file_stream_case(path, buffer, bytes, bytes, 1);
        if (bytes <= 1048576u)
            run_text_writer_case(path, bytes, 1);
        run_file_stream_read_case(path, buffer, bytes, chunk, 1);
        run_file_stream_read_case(path, buffer, bytes, bytes, 1);
    }
}

int main(int argc, char **argv) {
    static const size_t matrixSizes[] = {4096u, 1048576u, 67108864u};
    int matrix = 0;
    size_t bytes = 65536u;
    size_t samples = 3u;
    size_t index;
    struct cxcore_System_String *path;
    if (argc == 3 && strcmp(argv[1], "--matrix") == 0) {
        matrix = 1;
        if (!parse_positive(argv[2], &samples) || samples < 3u) {
            fputs("Usage: cxcore_io_benchmarks --matrix samples, samples >= 3\n",
                stderr);
            return 2;
        }
    } else if (argc == 3) {
        if (!parse_positive(argv[1], &bytes) || !parse_positive(argv[2], &samples) ||
            samples < 3u) {
            fputs("Usage: cxcore_io_benchmarks [bytes samples] | --matrix samples\n",
                stderr);
            return 2;
        }
    } else if (argc != 1) {
        fputs("Usage: cxcore_io_benchmarks [bytes samples] | --matrix samples\n",
            stderr);
        return 2;
    }
    path = cxcore_System_IO_Path_GetTempFileName();
    puts("benchmark,bytes,api_calls,elapsed_ms,mib_per_second,managed_allocations,managed_allocation_bytes,gc_collections,handles_before,handles_after");
    if (matrix) {
        for (index = 0; index < sizeof(matrixSizes) / sizeof(matrixSizes[0]);
            ++index) {
            run_io_size(path, matrixSizes[index], samples);
        }
    } else {
        run_io_size(path, bytes, samples);
    }
    cxcore_System_IO_File_Delete(path);
    return 0;
}
