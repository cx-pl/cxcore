#include "../../../src/cxcore.h"
#include <stdlib.h>

struct cxcore_System_Nullable _null = {0};

static void cx_nullable_validate(const struct cxcore_System_Nullable *value) {
    if (value == NULL || (unsigned char)value->_hasValue > 1u ||
        (value->_hasValue == 0u && value->_obj != CX_NULL) ||
        (value->_hasValue == 1u && value->_obj == CX_NULL)) abort();
}

void cxcore_System_Nullable_Null___const_get(void *__returnValue) {
    *(struct cxcore_System_Nullable *)__returnValue = _null;
}

cx_bool cxcore_System_Nullable_HasValue___const_get(const struct cxcore_System_Nullable * __this) {
    cx_nullable_validate(__this);
    return __this->_hasValue;
}

cx_ptr cx_nullable_get_reference(const struct cxcore_System_Nullable *value) {
    cx_nullable_validate(value);
    return value->_hasValue != 0u ? value->_obj : CX_NULL;
}

void cxcore_System_Nullable_Value___const_get(const struct cxcore_System_Nullable * __this,
                          void *__returnValue) {
    cx_ptr *destination = (cx_ptr *)__returnValue;
    if (destination == NULL) abort();
    // Generic T returns use a pointer cell in the erased C ABI. Preserve the
    // payload pointer so the caller can interpret it using its closed T layout.
    *destination = cxcore_System_Nullable_GetValueChecked(
        (struct cxcore_System_Nullable *)__this,
        (cx_ptr)__FILE__, (cx_int)__LINE__);
}

cx_ptr cxcore_System_Nullable_CreateDelegateStorage(cx_ptr value, cx_uint size) {
    const cx_action *source = (const cx_action *)value;
    cx_action *storage;
    if (source == NULL || size != sizeof(*source)) abort();
    storage = (cx_action *)cxcore_System_Memory_Alloc((cx_uint)sizeof(*storage));
    storage->__function = source->__function;
    cx_gc_store_reference((cx_ptr *)&storage->__environment,
                          (cx_ptr)source->__environment);
    cx_gc_store_reference((cx_ptr *)&storage->__target, source->__target);
    storage->__method = source->__method;
    cx_gc_store_reference((cx_ptr *)&storage->__invocation_list,
                          (cx_ptr)source->__invocation_list);
    return storage;
}

cx_ptr cxcore_System_Nullable_CreateTypedValueStorage(
    cx_ptr value, cx_uint size,
    cx_ptr typeInfoPointer) {
    const struct cxcore_System_Reflection_TypeInfo *typeInfo =
        (const struct cxcore_System_Reflection_TypeInfo *)typeInfoPointer;
    cx_ptr storage;
    if (value == CX_NULL || typeInfo == CX_NULL) abort();
    storage = cxcore_System_Memory_Alloc(size);
    if ((typeInfo->Flags & CX_REFLECTION_FLAG_TYPE_INTERFACE) != 0) {
        const struct cx_iface_ref *interfaceValue = value;
        if (size != sizeof(struct cx_iface_ref)) abort();
        if (interfaceValue->instance == CX_NULL ||
            interfaceValue->vtable == CX_NULL) abort();
        (void)cx_gc_store_interface_reference(
            (struct cx_iface_ref *)storage,
            *interfaceValue);
        return storage;
    }
    if (typeInfo->Size != size) abort();
    cx_gc_copy_value(storage, value, typeInfo);
    return storage;
}

cx_ptr cx_nullable_create_interface_storage(cx_ptr value) {
    const struct cx_iface_ref *interfaceValue =
        (const struct cx_iface_ref *)value;
    struct cx_iface_ref *storage;
    if (interfaceValue == NULL || interfaceValue->instance == CX_NULL ||
        interfaceValue->vtable == CX_NULL) abort();
    storage = cxcore_System_Memory_Alloc((cx_uint)sizeof(*storage));
    (void)cx_gc_store_interface_reference(storage, *interfaceValue);
    return storage;
}

cx_ptr cxcore_System_Nullable_GetValueChecked(
    struct cxcore_System_Nullable *value,
    cx_ptr fileName, cx_int line) {
    struct cxcore_System_InvalidOperationException *exception;
    if (value == NULL) abort();
    cx_nullable_validate(value);
    if (!value->_hasValue) {
        exception = (struct cxcore_System_InvalidOperationException *)
            cx_exception_allocate_durable(
                cxcore_System_InvalidOperationException___typeinfo.Size);
        cxcore_System_InvalidOperationException___constructor__2(
            exception, cx_nullable_wrap_payload(CX_NULL));
        cx_exception_throw((cx_ptr)exception, (const char *)fileName, line);
    }
    return value->_obj;
}
