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
#include "../platform/common/cxgc.h"

typedef struct cxcore_System_String cx_string;
typedef struct cxcore_System_Collections_Array cx_array;
typedef struct cx_iface_ref (*cx_get_enumerator_fn)(cx_ptr instance);
typedef cx_bool (*cx_move_next_fn)(cx_ptr instance);
typedef void (*cx_dispose_fn)(cx_ptr instance);
extern void cxcore_System_String___constructor__2(
    cx_string *value, cx_uint length, cx_ptr data);

enum {
    CX_IENUMERABLE_GET_ENUMERATOR_SLOT = 1,
    CX_IENUMERATOR_DISPOSE_SLOT = 1,
    CX_IENUMERATOR_MOVE_NEXT_SLOT = 3
};

static const char *topology_name = "flat";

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
    return count - 1u;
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

static cx_string *make_string(const char *value) {
    cx_uint length = (cx_uint)strlen(value);
    cx_byte *bytes = length == 0u ? CX_NULL
        : (cx_byte *)cxcore_System_Memory_Alloc(length);
    cx_string *result = (cx_string *)cxcore_System_Memory_Alloc(
        (cx_uint)sizeof(*result));
    if (length != 0u) memcpy(bytes, value, length);
    cxcore_System_String___constructor__2(result, length, bytes);
    return result;
}

static void print_sample(
    const char *name, size_t expectedEntries, size_t returnedEntries,
    size_t calls, double elapsed, size_t allocationCount,
    size_t allocationBytes, size_t collectionDelta, size_t handlesBefore,
    size_t handlesAfter) {
    double seconds = elapsed > 0.0 ? elapsed : 1.0e-9;
    printf("%s,%s,%zu,%zu,%zu,%.6f,%.0f,%zu,%zu,%zu,%zu,%zu\n",
        name, topology_name, expectedEntries, returnedEntries, calls, elapsed * 1000.0,
        (double)returnedEntries / seconds, allocationCount, allocationBytes,
        collectionDelta, handlesBefore, handlesAfter);
}

static size_t run_eager_sample(
    cx_string *root, cx_string *pattern, size_t expectedEntries,
    cxcore_System_IO_SearchOption searchOption,
    size_t *callsOut, double *elapsedOut, size_t *allocationsOut,
    size_t *allocationBytesOut, size_t *collectionsOut,
    size_t *handlesBeforeOut, size_t *handlesAfterOut) {
    size_t allocationCountBefore;
    size_t allocationBytesBefore;
    size_t collectionsBefore;
    size_t handlesBefore = open_handle_count();
    size_t returnedEntries;
    cx_array *entries;
    double start;
    allocationCountBefore = cx_memory_benchmark_allocation_count_get();
    allocationBytesBefore = cx_memory_benchmark_allocation_bytes_get();
    collectionsBefore = cx_memory_benchmark_collection_count_get();
    start = now_seconds();
    entries = cxcore_System_IO_Directory_GetFiles__3(
        root, pattern, searchOption);
    *elapsedOut = now_seconds() - start;
    returnedEntries = entries == CX_NULL ? 0u : (size_t)entries->_length;
    *callsOut = 1u;
    *allocationsOut = cx_memory_benchmark_allocation_count_get() -
        allocationCountBefore;
    *allocationBytesOut = cx_memory_benchmark_allocation_bytes_get() -
        allocationBytesBefore;
    *collectionsOut = cx_memory_benchmark_collection_count_get() -
        collectionsBefore;
    *handlesBeforeOut = handlesBefore;
    *handlesAfterOut = open_handle_count();
    if (returnedEntries != expectedEntries) {
        fprintf(stderr, "Eager enumeration returned %zu of %zu entries.\n",
            returnedEntries, expectedEntries);
        return SIZE_MAX;
    }
    return returnedEntries;
}

static size_t run_lazy_sample(
    cx_string *root, cx_string *pattern, size_t expectedEntries,
    size_t prefixLimit, cxcore_System_IO_SearchOption searchOption,
    size_t *callsOut, double *elapsedOut,
    size_t *allocationsOut, size_t *allocationBytesOut,
    size_t *collectionsOut, size_t *handlesBeforeOut,
    size_t *handlesAfterOut) {
    size_t allocationCountBefore;
    size_t allocationBytesBefore;
    size_t collectionsBefore;
    size_t handlesBefore = open_handle_count();
    size_t returnedEntries = 0;
    size_t calls = 0;
    double start;
    struct cx_iface_ref enumerable;
    struct cx_iface_ref enumerator;
    union cx_vtable_entry *enumerableVtable;
    union cx_vtable_entry *enumeratorVtable;
    allocationCountBefore = cx_memory_benchmark_allocation_count_get();
    allocationBytesBefore = cx_memory_benchmark_allocation_bytes_get();
    collectionsBefore = cx_memory_benchmark_collection_count_get();
    start = now_seconds();
    enumerable = cxcore_System_IO_Directory_EnumerateFiles__3(
        root, pattern, searchOption);
    if (enumerable.vtable == CX_NULL || enumerable.instance == CX_NULL) {
        fputs("Lazy enumeration returned an empty enumerable.\n", stderr);
        return SIZE_MAX;
    }
    enumerableVtable = (union cx_vtable_entry *)enumerable.vtable;
    enumerator = ((cx_get_enumerator_fn)enumerableVtable[
        CX_IENUMERABLE_GET_ENUMERATOR_SLOT].function)(enumerable.instance);
    if (enumerator.vtable == CX_NULL || enumerator.instance == CX_NULL) {
        fputs("Lazy enumeration returned an empty enumerator.\n", stderr);
        return SIZE_MAX;
    }
    enumeratorVtable = (union cx_vtable_entry *)enumerator.vtable;
    while (prefixLimit == 0u || returnedEntries < prefixLimit) {
        cx_bool moved = ((cx_move_next_fn)enumeratorVtable[
            CX_IENUMERATOR_MOVE_NEXT_SLOT].function)(enumerator.instance);
        ++calls;
        if (!moved) break;
        ++returnedEntries;
    }
    ((cx_dispose_fn)enumeratorVtable[
        CX_IENUMERATOR_DISPOSE_SLOT].function)(enumerator.instance);
    *elapsedOut = now_seconds() - start;
    *callsOut = calls;
    *allocationsOut = cx_memory_benchmark_allocation_count_get() -
        allocationCountBefore;
    *allocationBytesOut = cx_memory_benchmark_allocation_bytes_get() -
        allocationBytesBefore;
    *collectionsOut = cx_memory_benchmark_collection_count_get() -
        collectionsBefore;
    *handlesBeforeOut = handlesBefore;
    *handlesAfterOut = open_handle_count();
    if (prefixLimit == 0u && returnedEntries != expectedEntries) {
        fprintf(stderr, "Lazy enumeration returned %zu of %zu entries.\n",
            returnedEntries, expectedEntries);
        return SIZE_MAX;
    }
    if (prefixLimit != 0u && returnedEntries !=
            (expectedEntries < prefixLimit ? expectedEntries : prefixLimit)) {
        fprintf(stderr, "Lazy prefix returned %zu entries, expected %zu.\n",
            returnedEntries,
            expectedEntries < prefixLimit ? expectedEntries : prefixLimit);
        return SIZE_MAX;
    }
    return returnedEntries;
}

static int print_eager(
    cx_string *root, cx_string *pattern, size_t entries,
    cxcore_System_IO_SearchOption searchOption) {
    size_t calls;
    size_t allocations;
    size_t allocationBytes;
    size_t collections;
    size_t handlesBefore;
    size_t handlesAfter;
    double elapsed;
    size_t returned = run_eager_sample(root, pattern, entries, searchOption,
        &calls, &elapsed, &allocations, &allocationBytes, &collections,
        &handlesBefore, &handlesAfter);
    if (returned == SIZE_MAX) return 0;
    print_sample("directory_eager_files", entries, returned, calls, elapsed,
        allocations, allocationBytes, collections, handlesBefore, handlesAfter);
    return 1;
}

static int print_lazy(
    cx_string *root, cx_string *pattern, size_t entries, size_t prefixLimit,
    cxcore_System_IO_SearchOption searchOption) {
    size_t calls;
    size_t allocations;
    size_t allocationBytes;
    size_t collections;
    size_t handlesBefore;
    size_t handlesAfter;
    double elapsed;
    size_t returned = run_lazy_sample(root, pattern, entries, prefixLimit,
        searchOption, &calls, &elapsed, &allocations, &allocationBytes, &collections,
        &handlesBefore, &handlesAfter);
    if (returned == SIZE_MAX) return 0;
    print_sample(prefixLimit == 0u ? "directory_lazy_all_files"
        : "directory_lazy_first_10", entries, returned, calls, elapsed,
        allocations, allocationBytes, collections, handlesBefore, handlesAfter);
    return 1;
}

static void create_nested_tree(
    cx_string *directory, unsigned int level, unsigned int depth,
    unsigned int fanout, unsigned int filesPerLeaf) {
    unsigned int index;
    if (level == depth) {
        for (index = 0; index < filesPerLeaf; ++index) {
            char name[32];
            cx_string *path;
            (void)snprintf(name, sizeof(name), "entry-%08u.txt", index);
            path = cxcore_System_IO_Path_Combine(directory, make_string(name));
            cxcore_System_IO_File_WriteAllText(path, make_string(""));
        }
        return;
    }
    for (index = 0; index < fanout; ++index) {
        char name[32];
        cx_string *child;
        (void)snprintf(name, sizeof(name), "level-%02u-branch-%02u",
            level, index);
        child = cxcore_System_IO_Path_Combine(directory, make_string(name));
        cxcore_System_IO_Directory_CreateDirectory(child);
        create_nested_tree(child, level + 1u, depth, fanout, filesPerLeaf);
    }
}

int main(int argc, char **argv) {
    size_t entryCount = 512u;
    size_t sampleCount = 5u;
    size_t index;
    size_t unusedCalls;
    size_t unusedAllocations;
    size_t unusedAllocationBytes;
    size_t unusedCollections;
    size_t unusedHandlesBefore;
    size_t unusedHandlesAfter;
    double unusedElapsed;
    unsigned int nested = 0u;
    unsigned int depth = 3u;
    unsigned int fanout = 4u;
    unsigned int filesPerLeaf = 8u;
    size_t expectedEntries = entryCount;
    cxcore_System_IO_SearchOption searchOption =
        cxcore_System_IO_SearchOption_TopDirectoryOnly;
    cx_string *seed;
    cx_string *root;
    cx_string *pattern = make_string("*.txt");
    if (argc == 2 && strcmp(argv[1], "--nested") == 0) {
        nested = 1u;
        topology_name = "nested_d3_w4";
        entryCount = 0u;
        expectedEntries = 512u;
        searchOption = cxcore_System_IO_SearchOption_AllDirectories;
    } else if (argc == 3 && strcmp(argv[1], "--nested") == 0) {
        nested = 1u;
        topology_name = "nested_d3_w4";
        entryCount = 0u;
        expectedEntries = 512u;
        searchOption = cxcore_System_IO_SearchOption_AllDirectories;
        if (!parse_positive(argv[2], &sampleCount) || sampleCount < 3u) {
            fputs("Usage: cxcore_directory_benchmarks --nested [samples], samples >= 3\n",
                stderr);
            return 2;
        }
    } else if (argc == 3) {
        if (!parse_positive(argv[1], &entryCount) ||
            !parse_positive(argv[2], &sampleCount) || sampleCount < 3u) {
            fputs("Usage: cxcore_directory_benchmarks [entries samples], samples >= 3\n",
                stderr);
            return 2;
        }
    } else if (argc != 1) {
        fputs("Usage: cxcore_directory_benchmarks [entries samples], samples >= 3\n",
            stderr);
        return 2;
    }
    if (nested == 0u) expectedEntries = entryCount;
    seed = cxcore_System_IO_Path_GetTempFileName();
    cxcore_System_IO_File_Delete(seed);
    root = seed;
    cxcore_System_IO_Directory_CreateDirectory(root);
    if (nested != 0u) {
        create_nested_tree(root, 0u, depth, fanout, filesPerLeaf);
    } else for (index = 0; index < entryCount; ++index) {
        char name[32];
        cx_string *path;
        (void)snprintf(name, sizeof(name), "entry-%08u.txt", (unsigned)index);
        path = cxcore_System_IO_Path_Combine(root, make_string(name));
        cxcore_System_IO_File_WriteAllText(path, make_string(""));
    }
    puts("benchmark,topology,expected_entries,returned_entries,enumerator_calls,elapsed_ms,entries_per_second,managed_allocations,managed_allocation_bytes,gc_collections,handles_before,handles_after");
    for (index = 0; index < 2u; ++index) {
        if (run_eager_sample(root, pattern, expectedEntries, searchOption,
                &unusedCalls,
                &unusedElapsed, &unusedAllocations, &unusedAllocationBytes,
                &unusedCollections, &unusedHandlesBefore,
                &unusedHandlesAfter) == SIZE_MAX ||
            run_lazy_sample(root, pattern, expectedEntries, 0u, searchOption,
                &unusedCalls,
                &unusedElapsed, &unusedAllocations, &unusedAllocationBytes,
                &unusedCollections, &unusedHandlesBefore,
                &unusedHandlesAfter) == SIZE_MAX) {
            cxcore_System_IO_Directory_Delete__2(root, CX_TRUE);
            return 1;
        }
    }
    for (index = 0; index < sampleCount; ++index) {
        if (!print_eager(root, pattern, expectedEntries, searchOption) ||
            !print_lazy(root, pattern, expectedEntries, 0u, searchOption) ||
            !print_lazy(root, pattern, expectedEntries,
                expectedEntries < 10u ? expectedEntries : 10u,
                searchOption)) {
            cxcore_System_IO_Directory_Delete__2(root, CX_TRUE);
            return 1;
        }
    }
    cxcore_System_IO_Directory_Delete__2(root, CX_TRUE);
    return 0;
}
