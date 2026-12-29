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
#include <time.h>
#endif

#include "../src/.obj/cxcore.h"
#include "cxruntime.h"
#include "../platform/common/cxgc.h"

extern CX_CXCORE_DATA_API struct cxcore_System_Reflection_TypeInfo
    cxcore_System_DateTime___typeinfo;
extern CX_CXCORE_DATA_API struct cxcore_System_Reflection_TypeInfo
    cxcore_System_IDisposable___typeinfo;

typedef void (*nullable_benchmark_operation)(size_t iterations);

struct nullable_benchmark_case {
    const char *name;
    nullable_benchmark_operation operation;
};

static struct cxcore_System_Nullable value_root;
static struct cxcore_System_Nullable delegate_source_root;
static struct cx_iface_ref interface_source_root;
static struct cxcore_System_IO_StringWriter *interface_instance_root;
static struct cxcore_System_Collections_Array *array_root;
static cx_ptr boxed_root;
static volatile uint64_t benchmark_sink;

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

static int parse_positive(const char *text, size_t *value) {
    char *end = NULL;
    unsigned long long parsed = strtoull(text, &end, 10);
    if (text[0] == '\0' || end == text || *end != '\0' || parsed == 0 ||
        parsed > 100000000ull) return 0;
    *value = (size_t)parsed;
    return 1;
}

static cx_int *checked_int_payload(struct cxcore_System_Nullable *value) {
    return (cx_int *)cxcore_System_Nullable_GetValueChecked(value, CX_NULL, 0);
}

static struct cxcore_System_DateTime *checked_datetime_payload(
    struct cxcore_System_Nullable *value) {
    return (struct cxcore_System_DateTime *)
        cxcore_System_Nullable_GetValueChecked(value, CX_NULL, 0);
}

static void benchmark_action(void *environment) {
    (void)environment;
}

static void nullable_absent_check(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    const struct cxcore_System_Nullable absent = {0};
    for (index = 0; index < iterations; ++index) {
        checksum += (uint64_t)cxcore_System_Nullable_HasValue___const_get(&absent);
    }
    benchmark_sink += checksum;
}

static void nullable_reference_wrap_read(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    cx_ptr payload = (cx_ptr)cxcore_System_String_Empty___const_get();
    for (index = 0; index < iterations; ++index) {
        struct cxcore_System_Nullable value = cx_nullable_wrap_payload(payload);
        checksum += (uint64_t)(cx_nullable_get_reference(&value) == payload);
    }
    benchmark_sink += checksum;
}

static void nullable_checked_extract_reuse(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    cx_int value = 41;
    for (index = 0; index < iterations; ++index) {
        cx_nullable_store_primitive(&value_root, &value, (cx_uint)sizeof(value),
            &cxcore_System_Int___typeinfo);
        checksum += (uint64_t)*checked_int_payload(&value_root);
        ++value;
    }
    benchmark_sink += checksum;
}

static void nullable_lift_allocate_extract(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    const struct cxcore_System_Nullable absent = {0};
    cx_int value = 17;
    for (index = 0; index < iterations; ++index) {
        (void)cx_nullable_assign(&value_root, &absent);
        cx_nullable_store_primitive(&value_root, &value,
            (cx_uint)sizeof(value), &cxcore_System_Int___typeinfo);
        checksum += (uint64_t)*checked_int_payload(&value_root);
        ++value;
    }
    benchmark_sink += checksum;
}

static void nullable_box_unbox(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    for (index = 0; index < iterations; ++index) {
        boxed_root = cx_box_nullable_value(&value_root,
            (cx_uint)sizeof(cx_int), &cxcore_System_Int___typeinfo);
        if (boxed_root == CX_NULL) abort();
        checksum += (uint64_t)*(cx_int *)cx_unbox_value(
            boxed_root, &cxcore_System_Int___typeinfo);
    }
    benchmark_sink += checksum;
}

static void nullable_datetime_lift_allocate_extract(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    struct cxcore_System_DateTime value = {17, 3};
    const struct cxcore_System_Nullable absent = {0};
    for (index = 0; index < iterations; ++index) {
        struct cxcore_System_DateTime *stored;
        (void)cx_nullable_assign(&value_root, &absent);
        cx_nullable_store_primitive(&value_root, &value,
            (cx_uint)sizeof(value), &cxcore_System_DateTime___typeinfo);
        stored = checked_datetime_payload(&value_root);
        checksum += (uint64_t)stored->_milliseconds +
            (uint64_t)(cx_uint)stored->_offset;
        ++value._milliseconds;
        value._offset = (cx_short)((value._offset + 1) % 12);
    }
    benchmark_sink += checksum;
}

static void nullable_datetime_box_unbox(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    struct cxcore_System_DateTime value = {23, 7};
    for (index = 0; index < iterations; ++index) {
        struct cxcore_System_DateTime *unboxed;
        cx_nullable_store_primitive(&value_root, &value,
            (cx_uint)sizeof(value), &cxcore_System_DateTime___typeinfo);
        boxed_root = cx_box_nullable_value(&value_root,
            (cx_uint)sizeof(value), &cxcore_System_DateTime___typeinfo);
        if (boxed_root == CX_NULL) abort();
        unboxed = (struct cxcore_System_DateTime *)cx_unbox_value(
            boxed_root, &cxcore_System_DateTime___typeinfo);
        checksum += (uint64_t)unboxed->_milliseconds +
            (uint64_t)(cx_uint)unboxed->_offset;
        ++value._milliseconds;
        value._offset = (cx_short)((value._offset + 1) % 12);
    }
    benchmark_sink += checksum;
}

static void nullable_delegate_assign_extract(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    for (index = 0; index < iterations; ++index) {
        cx_action *stored;
        cx_nullable_assign_delegate(&value_root, &delegate_source_root,
            (cx_uint)sizeof(cx_action));
        stored = (cx_action *)cxcore_System_Nullable_GetValueChecked(
            &value_root, CX_NULL, 0);
        if (stored->__function != benchmark_action ||
            stored->__environment != CX_NULL) abort();
        checksum += (uint64_t)(stored->__function == benchmark_action);
    }
    benchmark_sink += checksum;
}

static void nullable_interface_lift_extract(size_t iterations) {
    size_t index;
    uint64_t checksum = 0;
    const struct cxcore_System_Nullable absent = {0};
    for (index = 0; index < iterations; ++index) {
        struct cx_iface_ref *stored;
        struct cxcore_System_Nullable lifted;
        cx_ptr storage;
        (void)cx_nullable_assign(&value_root, &absent);
        storage = cxcore_System_Nullable_CreateTypedValueStorage(
            (cx_ptr)&interface_source_root,
            (cx_uint)sizeof(interface_source_root),
            (cx_ptr)&cxcore_System_IDisposable___typeinfo);
        if (storage == CX_NULL) abort();
        lifted = cx_nullable_wrap_payload(storage);
        (void)cx_nullable_assign(&value_root, &lifted);
        stored = (struct cx_iface_ref *)cxcore_System_Nullable_GetValueChecked(
            &value_root, CX_NULL, 0);
        if (stored->instance != interface_source_root.instance ||
            stored->vtable != interface_source_root.vtable ||
            stored->owner != interface_source_root.owner) abort();
        checksum += (uint64_t)(stored->instance == interface_instance_root);
    }
    benchmark_sink += checksum;
}

static void plain_managed_array_fill_32(size_t iterations) {
    const cx_uint count = 32u;
    size_t iteration;
    uint64_t checksum = 0;
    for (iteration = 0; iteration < iterations; ++iteration) {
        cx_uint index;
        array_root = cx_array_new(count, (cx_uint)sizeof(cx_int));
        if (array_root == CX_NULL || array_root->_data == CX_NULL) abort();
        for (index = 0; index < count; ++index) {
            cx_int value = (cx_int)(iteration + index);
            memcpy((cx_byte *)array_root->_data + index * sizeof(value),
                &value, sizeof(value));
        }
        for (index = 0; index < count; ++index) {
            cx_int value;
            memcpy(&value, (cx_byte *)array_root->_data + index * sizeof(value),
                sizeof(value));
            checksum += (uint64_t)value;
        }
        array_root = CX_NULL;
    }
    benchmark_sink += checksum;
}

static void nullable_managed_array_fill_32(size_t iterations) {
    const cx_uint count = 32u;
    size_t iteration;
    uint64_t checksum = 0;
    for (iteration = 0; iteration < iterations; ++iteration) {
        cx_uint index;
        array_root = cx_array_new(count,
            (cx_uint)sizeof(struct cxcore_System_Nullable));
        if (array_root == CX_NULL || array_root->_data == CX_NULL) abort();
        for (index = 0; index < count; ++index) {
            struct cxcore_System_Nullable *slot =
                &((struct cxcore_System_Nullable *)array_root->_data)[index];
            cx_int value = (cx_int)(iteration + index);
            cx_nullable_store_primitive(slot, &value,
                (cx_uint)sizeof(value), &cxcore_System_Int___typeinfo);
        }
        for (index = 0; index < count; ++index) {
            struct cxcore_System_Nullable *slot =
                &((struct cxcore_System_Nullable *)array_root->_data)[index];
            checksum += (uint64_t)*checked_int_payload(slot);
        }
        array_root = CX_NULL;
    }
    benchmark_sink += checksum;
}

static const struct nullable_benchmark_case cases[] = {
    {"nullable_absent_check", nullable_absent_check},
    {"nullable_reference_wrap_read", nullable_reference_wrap_read},
    {"nullable_int_checked_extract_reuse", nullable_checked_extract_reuse},
    {"nullable_int_lift_allocate_extract", nullable_lift_allocate_extract},
    {"nullable_int_box_unbox", nullable_box_unbox},
    {"nullable_datetime_lift_allocate_extract",
        nullable_datetime_lift_allocate_extract},
    {"nullable_datetime_box_unbox", nullable_datetime_box_unbox},
    {"nullable_delegate_assign_extract", nullable_delegate_assign_extract},
    {"nullable_interface_lift_extract", nullable_interface_lift_extract},
    {"managed_int_array_fill_32", plain_managed_array_fill_32},
    {"managed_nullable_int_array_fill_extract_32",
        nullable_managed_array_fill_32},
};

static void run_case(const struct nullable_benchmark_case *benchmark,
                     size_t iterations, size_t samples) {
    size_t sample;
    array_root = CX_NULL;
    boxed_root = CX_NULL;
    cx_gc_collect();
    for (sample = 0; sample < 2u; ++sample)
        benchmark->operation(iterations / 10u + 1u);
    for (sample = 0; sample < samples; ++sample) {
        array_root = CX_NULL;
        boxed_root = CX_NULL;
        cx_gc_collect();
        size_t allocations_before = cx_memory_benchmark_allocation_count_get();
        size_t allocation_bytes_before = cx_memory_benchmark_allocation_bytes_get();
        size_t collections_before = cx_memory_benchmark_collection_count_get();
        size_t allocations_after;
        size_t allocation_bytes_after;
        size_t collections_after;
        double start = now_seconds();
        double elapsed;
        benchmark->operation(iterations);
        elapsed = now_seconds() - start;
        allocations_after = cx_memory_benchmark_allocation_count_get();
        allocation_bytes_after = cx_memory_benchmark_allocation_bytes_get();
        collections_after = cx_memory_benchmark_collection_count_get();
        printf("%s,%zu,%zu,%.6f,%.3f,%zu,%zu,%zu,%llu\n",
            benchmark->name, sample + 1u, iterations, elapsed * 1000.0,
            elapsed * 1000000000.0 / (double)iterations,
            allocations_after - allocations_before,
            allocation_bytes_after - allocation_bytes_before,
            collections_after - collections_before,
            (unsigned long long)benchmark_sink);
    }
}

int main(int argc, char **argv) {
    size_t iterations = 10000u;
    size_t samples = 5u;
    size_t index;
    struct cx_gc_root_region roots[] = {
        {&value_root, (cx_uint)sizeof(value_root)},
        {&delegate_source_root, (cx_uint)sizeof(delegate_source_root)},
        {&interface_source_root, (cx_uint)sizeof(interface_source_root)},
        {&interface_instance_root, (cx_uint)sizeof(interface_instance_root)},
        {&array_root, (cx_uint)sizeof(array_root)},
        {&boxed_root, (cx_uint)sizeof(boxed_root)},
    };
    if (argc > 3 || (argc > 1 && !parse_positive(argv[1], &iterations)) ||
        (argc > 2 && (!parse_positive(argv[2], &samples) || samples < 3u))) {
        fputs("Usage: cxcore_nullable_benchmarks [iterations] [samples>=3]\n",
            stderr);
        return 2;
    }
    cx_gc_register_static_roots(roots, (cx_uint)(sizeof(roots) / sizeof(roots[0])));
    {
        cx_action action = {0};
        action.__function = benchmark_action;
        delegate_source_root._obj =
            cxcore_System_Nullable_CreateDelegateStorage(
                (cx_ptr)&action, (cx_uint)sizeof(action));
        if (delegate_source_root._obj == CX_NULL) return 4;
        delegate_source_root._hasValue = CX_TRUE;
    }
    interface_instance_root = (struct cxcore_System_IO_StringWriter *)
        cxcore_System_Memory_Alloc(
            (cx_uint)sizeof(*interface_instance_root));
    if (interface_instance_root == CX_NULL) return 5;
    cxcore_System_IO_StringWriter___constructor(interface_instance_root);
    interface_source_root = cx_safe_cast_object_to_interface(
        (cx_ptr)interface_instance_root,
        &cxcore_System_IDisposable___typeinfo);
    if (interface_source_root.instance != (cx_ptr)interface_instance_root ||
        interface_source_root.vtable == CX_NULL) return 6;
    value_root = cx_nullable_wrap_payload(cxcore_System_Nullable_CreateTypedValueStorage(
        (cx_ptr)&(cx_int){1}, (cx_uint)sizeof(cx_int),
        (cx_ptr)&cxcore_System_Int___typeinfo));
    if (value_root._obj == CX_NULL) return 3;
    fprintf(stderr, "layout: nullable_size=%zu int_size=%zu\n",
        sizeof(struct cxcore_System_Nullable), sizeof(cx_int));
    puts("benchmark,sample,iterations,elapsed_ms,ns_per_operation,allocations,allocation_bytes,gc_collections,checksum");
    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); ++index)
        run_case(&cases[index], iterations, samples);
    return 0;
}
