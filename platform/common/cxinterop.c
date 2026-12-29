#include "cxcore.h"
#include "cxgc.h"
#include "../platform.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static CX_THREAD_LOCAL cx_uint cx_saved_last_error;
static CX_THREAD_LOCAL cx_int cx_saved_errno;

void cx_interop_capture_last_error(void) {
    cx_saved_last_error = cx_platform_last_error();
}

void cx_interop_capture_errno(void) { cx_saved_errno = errno; }
cx_uint cx_interop_last_error(void) { return cx_saved_last_error; }
cx_int cx_interop_errno(void) { return cx_saved_errno; }

CX_STRING_DEF(cx_native_null_function, "Native function symbol is null");
CX_STRING_DEF(cx_native_null_result, "A native function returned null for a non-null result.");
CX_STRING_DEF(cx_native_stack_failure, "Native stack allocation count is invalid or exceeds 1 MiB");
CX_STRING_DEF(cx_native_argument_parameter, "function");
CX_STRING_DEF(cx_native_count_parameter, "count");
CX_STRING_DEF(cx_native_element_size_parameter, "elementSize");

void cx_interop_require_function(cx_bool nonnull) {
    if (!nonnull) {
        struct cxcore_System_ArgumentException *error =
            cx_exception_allocate_durable(cxcore_System_ArgumentException___typeinfo.Size);
        cxcore_System_ArgumentException___constructor__3(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_native_null_function),
            cx_nullable_wrap_payload((cx_ptr)&cx_native_argument_parameter));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
}

void cx_interop_require_nonnull_argument(cx_bool nonnull) {
    if (!nonnull) {
        struct cxcore_System_ArgumentNullException *error =
            cx_exception_allocate_durable(
                cxcore_System_ArgumentNullException___typeinfo.Size);
        cxcore_System_ArgumentNullException___constructor(error);
        cx_exception_throw((struct cxcore_System_Exception *)error,
                           __FILE__, __LINE__);
    }
}

cx_ptr cx_interop_require_nonnull_result(cx_ptr result) {
    if (result == CX_NULL) {
        struct cxcore_System_InvalidOperationException *error =
            cx_exception_allocate_durable(
                cxcore_System_InvalidOperationException___typeinfo.Size);
        cxcore_System_InvalidOperationException___constructor__2(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_native_null_result));
        cx_exception_throw((struct cxcore_System_Exception *)error,
                           __FILE__, __LINE__);
    }
    return result;
}

struct cx_iface_ref cx_interop_require_nonnull_interface_result(
    struct cx_iface_ref result) {
    if (result.vtable == CX_NULL || result.instance == CX_NULL) {
        (void)cx_interop_require_nonnull_result(CX_NULL);
    }
    return result;
}

void cx_interop_symbol_require(const void *symbol, size_t size) {
    uintptr_t address = 0;
    cx_interop_require_function(symbol != NULL && size == sizeof(address));
    memcpy(&address, symbol, size);
    // Supported Win32/Win64/Linux-x64 procedure representations; also reject
    // WGL's documented failure sentinel values before any typed call.
    cx_interop_require_function(address > 3 && address != UINTPTR_MAX);
}

void cx_interop_callback_enter(struct cx_native_callback_scope *scope) {
    scope->saved_errno = errno;
    scope->saved_last_error = cx_platform_last_error();
    scope->resumed = cx_gc_resume_native_callback();
    scope->attached = cx_gc_enter_thread();
    scope->previous_exception = *cx_exception_thread_state();
}

void cx_interop_callback_leave(struct cx_native_callback_scope *scope) {
    cx_exception_restore(&scope->previous_exception);
    if (scope->resumed) cx_gc_park_native_callback();
    else cx_gc_leave_thread(scope->attached);
    cx_platform_set_last_error(scope->saved_last_error);
    errno = scope->saved_errno;
}

void *cx_interop_context_alloc(size_t size) {
    void *context = malloc(size);
    if (context == NULL) abort();
    return context;
}

cx_ulong cx_interop_stack_size(cx_long count, cx_ulong elementSize) {
    if (count < 0 || (elementSize != 0u &&
        (cx_ulong)count > 1024u * 1024u / elementSize)) {
        struct cxcore_System_ArgumentOutOfRangeException *error =
            cx_exception_allocate_durable(
                cxcore_System_ArgumentOutOfRangeException___typeinfo.Size);
        cxcore_System_ArgumentOutOfRangeException___constructor__3(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_native_stack_failure),
            cx_nullable_wrap_payload((cx_ptr)&cx_native_count_parameter));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    if (elementSize == 0u) {
        struct cxcore_System_ArgumentOutOfRangeException *error =
            cx_exception_allocate_durable(
                cxcore_System_ArgumentOutOfRangeException___typeinfo.Size);
        cxcore_System_ArgumentOutOfRangeException___constructor__3(
            error, cx_nullable_wrap_payload((cx_ptr)&cx_native_stack_failure),
            cx_nullable_wrap_payload((cx_ptr)&cx_native_element_size_parameter));
        cx_exception_throw((struct cxcore_System_Exception *)error, __FILE__, __LINE__);
    }
    return count == 0 ? 1 : (cx_ulong)count * elementSize;
}

void *cx_interop_context_alloc_aligned(size_t size, size_t alignment) {
    void *allocation;
    void *context;
    if (alignment < sizeof(void *)) alignment = sizeof(void *);
    cx_interop_require_function(size <= SIZE_MAX - alignment - sizeof(void *));
    allocation = cx_interop_context_alloc(size + alignment - 1 + sizeof(void *));
    context = cx_interop_align_pointer((char *)allocation + sizeof(void *), alignment);
    ((void **)context)[-1] = allocation;
    return context;
}
void cx_interop_context_free_aligned(void *context) { free(((void **)context)[-1]); }
