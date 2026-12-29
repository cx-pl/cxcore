// Native acceptance checks must remain active in optimized builds.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

#include "../src/cxcore.h"
#include "../include/cxruntime.h"

typedef struct cxcore_System_Reflection_TypeInfo type_info;

static void assert_reflection_string(
    const struct cxcore_System_String *value,
    const char *expected) {
    cx_uint length = (cx_uint)strlen(expected);
    assert(value != CX_NULL);
    assert(cxcore_System_String_Length___const_get(value) == length);
    for (cx_uint index = 0; index < length; index++) {
        assert(cxcore_System_String_Item___const_get(value, index) ==
               (cx_char)(cx_byte)expected[index]);
    }
}

static cx_ptr reflection_echo_argument(
    cx_ptr target, const cx_ptr *arguments, cx_uint argumentCount) {
    (void)target;
    return argumentCount == 1u && arguments != CX_NULL
        ? arguments[0]
        : CX_NULL;
}

struct test_base {
    cx_ptr vtable;
};
struct test_derived {
    struct test_base __base;
};

static type_info base_type = {.Hash = 1};
static type_info derived_type;
static type_info interface_type = {
    .Hash = 3,
    .Flags = CX_REFLECTION_FLAG_TYPE_INTERFACE,
};
static type_info base_interface_type = {
    .Hash = 5,
    .Flags = CX_REFLECTION_FLAG_TYPE_INTERFACE,
};
static type_info boxed_struct_type;
static union cx_vtable_entry derived_vtable[] = {{.data = &derived_type}};
static union cx_vtable_entry interface_vtable[] = {{.data = &derived_type}};
static union cx_vtable_entry base_interface_vtable[] = {{.data = &derived_type}};
static const struct cx_interface_impl interfaces[] = {
    {&interface_type, interface_vtable},
    {&base_interface_type, base_interface_vtable},
};
static const struct cx_reflection_field fields[] = {
    {CX_REFLECTION_FLAG_VISIBILITY_PRIVATE, 0, &base_type, "value",
     sizeof(cx_int), CX_REFLECTION_NO_GENERIC_PARAMETER},
};
static const struct cx_reflection_parameter parameters[] = {
    {0, &base_type, "scale", CX_NULL},
};
static const struct cx_reflection_function functions[] = {
    {
        CX_REFLECTION_FLAG_VISIBILITY_PUBLIC | CX_REFLECTION_FLAG_VIRTUAL,
        1,
        &base_type,
        "Read",
        parameters,
        1,
    },
};
static const struct cx_runtime_type_info runtime_type_info = {
    .interfaces = interfaces,
    .interfaceCount = 2,
    .fields = fields,
    .fieldCount = 1,
    .functions = functions,
    .functionCount = 1,
};
static type_info derived_type = {
    .Hash = 2,
    .BaseType = {._hasValue = 1u, ._obj = &base_type},
    .RuntimeTypeInfo = (cx_ptr)&runtime_type_info,
    .GenericArity = 1,
};

static const cx_ptr echo_int_type_arguments[] = {&base_type};
static const cx_ptr echo_interface_type_arguments[] = {&interface_type};

static cx_int generic_virtual_echo_int(cx_ptr receiver, cx_int value) {
    (void)receiver;
    return value + 1;
}

static cx_int generic_virtual_echo_interface(cx_ptr receiver, cx_int value) {
    (void)receiver;
    return value + 2;
}

static struct cx_generic_virtual_registration echo_int_registration = {
    &derived_type,
    "Example.Base.Echo`1(T)->T",
    echo_int_type_arguments,
    1,
    "Example.Derived.Echo<int>",
    (cx_vtable_function)generic_virtual_echo_int,
    CX_NULL,
};
static struct cx_generic_virtual_registration echo_interface_registration = {
    &derived_type,
    "Example.Base.Echo`1(T)->T",
    echo_interface_type_arguments,
    1,
    "Example.Derived.Echo<IExample>",
    (cx_vtable_function)generic_virtual_echo_interface,
    CX_NULL,
};
static struct cx_generic_virtual_registration echo_int_duplicate_registration = {
    &derived_type,
    "Example.Base.Echo`1(T)->T",
    echo_int_type_arguments,
    1,
    "Example.Derived.Echo<int>",
    (cx_vtable_function)generic_virtual_echo_interface,
    CX_NULL,
};

struct boxed_struct_value {
    cx_int value;
};

static type_info boxed_struct_scalar_type = {
    .Flags = CX_REFLECTION_FLAG_TYPE_ENUM,
    .Size = (cx_uint)sizeof(cx_int),
};
static const struct cx_reflection_field boxed_struct_fields[] = {
    {CX_REFLECTION_FLAG_VISIBILITY_PRIVATE,
     (cx_uint)offsetof(struct boxed_struct_value, value),
     &boxed_struct_scalar_type, "value",
     (cx_uint)sizeof(((struct boxed_struct_value *)0)->value),
     CX_REFLECTION_NO_GENERIC_PARAMETER},
};

static cx_int boxed_struct_add(cx_ptr instance, cx_int amount) {
    struct boxed_struct_value *value = (struct boxed_struct_value *)instance;
    value->value += amount;
    return value->value;
}

static union cx_vtable_entry boxed_struct_interface_vtable[] = {
    {.data = &boxed_struct_type},
    {.function = (cx_vtable_function)boxed_struct_add},
};
static const struct cx_interface_impl boxed_struct_interfaces[] = {
    {&interface_type, boxed_struct_interface_vtable},
};
static const struct cx_runtime_type_info boxed_struct_runtime_type_info = {
    .interfaces = boxed_struct_interfaces,
    .interfaceCount = 1,
    .fields = boxed_struct_fields,
    .fieldCount = 1,
};
static type_info boxed_struct_type = {
    .Hash = 4,
    .Flags = CX_REFLECTION_FLAG_TYPE_STRUCT,
    .Size = sizeof(struct boxed_struct_value),
    .RuntimeTypeInfo = (cx_ptr)&boxed_struct_runtime_type_info,
};

static const type_info *module_test_type(void) {
    return &cxcore_System_Int___typeinfo;
}

static const type_info *module_test_null_type(void) {
    return CX_NULL;
}

static const struct cx_module_info *module_test_core_module(void) {
    return (const struct cx_module_info *)cxcore_System_Int___typeinfo._module;
}

static const struct cx_module_info *module_test_null_module(void) {
    return CX_NULL;
}

static const struct cx_module_info module_test_missing_types = {
    .formatVersion = CX_MODULE_METADATA_FORMAT_VERSION,
    .name = "missing-types",
    .typeCount = 1u,
    .types = CX_NULL,
};

static const type_info *const module_test_null_type_entry_types[] = {CX_NULL};

static const struct cx_module_info module_test_null_type_entry = {
    .formatVersion = CX_MODULE_METADATA_FORMAT_VERSION,
    .name = "null-type-entry",
    .typeCount = 1u,
    .types = module_test_null_type_entry_types,
};

static const struct cx_module_info *module_test_missing_types_module(void) {
    return &module_test_missing_types;
}

static const struct cx_module_info *module_test_null_type_entry_module(void) {
    return &module_test_null_type_entry;
}

static const char module_test_array_type_key[] = "m27-module-array-reader";

static struct cxcore_System_Collections_Array *module_test_array_reader(
    cx_ptr value, cx_uint maximumLength) {
    return cx_reflection_array_values(value, module_test_array_type_key,
        (cx_uint)sizeof(cx_int), &cxcore_System_Int___typeinfo, 1u,
        maximumLength);
}

static struct cxcore_System_Collections_Array *module_test_null_array_reader(
    cx_ptr value, cx_uint maximumLength) {
    (void)value;
    (void)maximumLength;
    return CX_NULL;
}

static void assert_invalid_generic_arguments(
    struct cx_module_info descriptor) {
    struct cxcore_System_Reflection_ModuleInfo module =
        cx_module_info_wrap(&descriptor);
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cxcore_System_Reflection_ModuleInfo_GetGenericArguments(
            &module, cxcore_System_Int___typeinfo);
        assert(!"invalid generic metadata must throw");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void assert_invalid_module_reference(
    struct cx_module_info descriptor, cx_uint index) {
    struct cxcore_System_Reflection_ModuleInfo module =
        cx_module_info_wrap(&descriptor);
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cxcore_System_Reflection_ModuleInfo_GetReference(&module, index);
        assert(!"invalid module reference metadata must throw");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void assert_invalid_module_annotation(
    struct cx_module_info descriptor, cx_uint index) {
    struct cxcore_System_Reflection_ModuleInfo module =
        cx_module_info_wrap(&descriptor);
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cxcore_System_Reflection_ModuleInfo_GetAnnotation(&module, index);
        assert(!"invalid module annotation metadata must throw");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void test_module_metadata_format(void) {
    const cx_reflection_element_provider arguments[] = {module_test_type};
    const cx_reflection_element_provider null_arguments[] = {CX_NULL};
    const struct cx_reflection_generic_entry generic_types[] = {
        {module_test_type, arguments, 1u},
    };
    const struct cx_reflection_generic_entry missing_arguments[] = {
        {module_test_type, CX_NULL, 1u},
    };
    const struct cx_reflection_generic_entry null_argument_provider[] = {
        {module_test_type, null_arguments, 1u},
    };
    const struct cx_reflection_generic_entry null_argument_value[] = {
        {module_test_type, (const cx_reflection_element_provider[]){module_test_null_type}, 1u},
    };
    const struct cx_reflection_array_entry array_readers[] = {
        {&cxcore_System_Int___typeinfo, 3u, module_test_array_reader, module_test_type},
        {&cxcore_System_Int___typeinfo, 4u, module_test_null_array_reader, module_test_type},
        {&cxcore_System_Int___typeinfo, 5u, CX_NULL, module_test_type},
        {&cxcore_System_Int___typeinfo, 6u, module_test_array_reader, CX_NULL},
        {&cxcore_System_Int___typeinfo, 7u, module_test_array_reader, module_test_null_type},
    };
    const cx_module_info_provider references[] = {
        module_test_core_module,
        CX_NULL,
        module_test_null_module,
        module_test_missing_types_module,
        module_test_null_type_entry_module,
    };
    const struct cx_annotation_info valid_annotations[] = {
        {&cxcore_System_Int___typeinfo, 0u, 0u, "Function", "member",
         "type", CX_NULL, 0u},
    };
    const struct cx_annotation_info null_declaring_type[] = {
        {CX_NULL, 0u, 0u, "Function", "member", "type", CX_NULL, 0u},
    };
    const struct cx_annotation_info missing_annotation_arguments[] = {
        {&cxcore_System_Int___typeinfo, 0u, 0u, "Function", "member",
         "type", CX_NULL, 1u},
    };
    struct cx_module_info descriptor = {
        .formatVersion = 1u,
        .name = "format-test",
        .version = "1.0",
        .genericTypes = generic_types,
        .genericTypeCount = 1u,
        .arrayReaders = array_readers,
        .arrayReaderCount = 5u,
        .references = references,
        .referenceCount = 5u,
    };
    struct cxcore_System_Reflection_ModuleInfo module = cx_module_info_wrap(&descriptor);
    struct cxcore_System_Collections_Array *generic_arguments =
        cxcore_System_Reflection_ModuleInfo_GetGenericArguments(
            &module, cxcore_System_Int___typeinfo);
    type_info element_type = cxcore_System_Reflection_ModuleInfo_GetFunctionArrayElementType(
        &module, cxcore_System_Int___typeinfo, 3u);

    assert(CX_MODULE_METADATA_FORMAT_VERSION == 1u);
    assert(module._descriptor == &descriptor);
    assert_reflection_string(module.Name, "format-test");
    assert(generic_arguments->_length == 1u);
    assert(((type_info *)generic_arguments->_data)[0].Hash == cxcore_System_Int___typeinfo.Hash);
    {
        struct cx_gc_root_handle *generic_arguments_root =
            cx_gc_add_root(&generic_arguments,
                           (cx_uint)sizeof(generic_arguments));
        cx_gc_collect();
        assert(generic_arguments->_length == 1u &&
               ((type_info *)generic_arguments->_data)[0].Name != CX_NULL &&
               ((type_info *)generic_arguments->_data)[0].Hash ==
                   cxcore_System_Int___typeinfo.Hash);
        cx_gc_remove_root(generic_arguments_root);
    }
    {
        struct cxcore_System_Reflection_ModuleInfo reference =
            cxcore_System_Reflection_ModuleInfo_GetReference(&module, 0u);
        struct cx_gc_root_handle *reference_root =
            cx_gc_add_root(&reference, (cx_uint)sizeof(reference));
        assert_reflection_string(reference.Name, "cxcore");
        assert(reference.Types != CX_NULL && reference.Types->_length != 0u);
        cx_gc_collect();
        assert_reflection_string(reference.Name, "cxcore");
        assert(reference.Types != CX_NULL && reference.Types->_length != 0u &&
               ((type_info *)reference.Types->_data)[0].Name != CX_NULL);
        cx_gc_remove_root(reference_root);
    }
    assert(cxcore_System_Reflection_ModuleInfo_CanReadFunctionArray(
        &module, cxcore_System_Int___typeinfo, 3u));
    assert(element_type.Hash == cxcore_System_Int___typeinfo.Hash);
    assert(!cxcore_System_Reflection_ModuleInfo_CanReadFunctionArray(
        &module, cxcore_System_Int___typeinfo, 5u));
    assert(!cxcore_System_Reflection_ModuleInfo_CanReadFunctionArray(
        &module, cxcore_System_Int___typeinfo, 6u));
    assert(cxcore_System_Reflection_ModuleInfo_CanReadFunctionArray(
        &module, cxcore_System_Int___typeinfo, 7u));

    {
        struct cx_module_info annotation_descriptor = descriptor;
        struct cxcore_System_Reflection_ModuleInfo annotation_module;
        struct cxcore_System_Reflection_AnnotationInfo annotation;
        annotation_descriptor.annotations = valid_annotations;
        annotation_descriptor.annotationCount = 1u;
        annotation_module = cx_module_info_wrap(&annotation_descriptor);
        annotation = cxcore_System_Reflection_ModuleInfo_GetAnnotation(
            &annotation_module, 0u);
        assert(annotation.DeclaringType.Hash ==
                   cxcore_System_Int___typeinfo.Hash &&
               annotation.ArgumentNames != CX_NULL &&
               annotation.ArgumentExpressions != CX_NULL &&
               annotation.ArgumentValues != CX_NULL &&
               annotation.ArgumentValues->_length == 0u);

        annotation_descriptor.annotations = CX_NULL;
        assert_invalid_module_annotation(annotation_descriptor, 0u);
        annotation_descriptor.annotations = null_declaring_type;
        assert_invalid_module_annotation(annotation_descriptor, 0u);
        annotation_descriptor.annotations = missing_annotation_arguments;
        assert_invalid_module_annotation(annotation_descriptor, 0u);
    }

    {
        struct cx_module_info malformed_descriptor = descriptor;
        struct cxcore_System_Reflection_ModuleInfo malformed_module;
        malformed_descriptor.arrayReaders = CX_NULL;
        malformed_module = cx_module_info_wrap(&malformed_descriptor);
        assert(!cxcore_System_Reflection_ModuleInfo_CanReadFunctionArray(
            &malformed_module, cxcore_System_Int___typeinfo, 3u));
    }

    {
        struct cx_module_info malformed_descriptor = descriptor;
        malformed_descriptor.genericTypes = CX_NULL;
        assert_invalid_generic_arguments(malformed_descriptor);
        malformed_descriptor.genericTypes = missing_arguments;
        assert_invalid_generic_arguments(malformed_descriptor);
        malformed_descriptor.genericTypes = null_argument_provider;
        assert_invalid_generic_arguments(malformed_descriptor);
        malformed_descriptor.genericTypes = null_argument_value;
        assert_invalid_generic_arguments(malformed_descriptor);
    }

    {
        struct cx_module_info malformed_descriptor = descriptor;
        type_info closed_type = cxcore_System_Int___typeinfo;
        closed_type.GenericArity = 1u;
        closed_type._module = &malformed_descriptor;
        malformed_descriptor.genericTypeCount = 1u;
        malformed_descriptor.genericTypes = CX_NULL;
        assert(cx_module_get_generic_argument(
            &malformed_descriptor, &closed_type, 0u) == CX_NULL);
        malformed_descriptor.genericTypes = missing_arguments;
        assert(cx_module_get_generic_argument(
            &malformed_descriptor, &closed_type, 0u) == CX_NULL);
        malformed_descriptor.genericTypes = null_argument_provider;
        assert(cx_module_get_generic_argument(
            &malformed_descriptor, &closed_type, 0u) == CX_NULL);
        malformed_descriptor.genericTypes = null_argument_value;
        assert(cx_module_get_generic_argument(
            &malformed_descriptor, &closed_type, 0u) == CX_NULL);
    }

    {
        struct cx_module_info malformed_descriptor = descriptor;
        malformed_descriptor.references = CX_NULL;
        malformed_descriptor.referenceCount = 1u;
        assert_invalid_module_reference(malformed_descriptor, 0u);
        malformed_descriptor = descriptor;
        assert_invalid_module_reference(malformed_descriptor, 1u);
        assert_invalid_module_reference(malformed_descriptor, 2u);
        assert_invalid_module_reference(descriptor, 3u);
        assert_invalid_module_reference(descriptor, 4u);
    }

    {
        struct cxcore_System_Collections_Array *source =
            cx_array_with_type(cx_array_new(3u, (cx_uint)sizeof(cx_int)),
                               module_test_array_type_key);
        cx_int *source_values = (cx_int *)source->_data;
        struct cxcore_System_Collections_Array *snapshot = CX_NULL;
        struct cx_gc_root_handle *source_root =
            cx_gc_add_root(&source, (cx_uint)sizeof(source));
        struct cx_gc_root_handle *snapshot_root =
            cx_gc_add_root(&snapshot, (cx_uint)sizeof(snapshot));
        cx_ptr *boxed_values;
        source_values[0] = 17;
        source_values[1] = -4;
        source_values[2] = 91;
        snapshot = cxcore_System_Reflection_ModuleInfo_ReadFunctionArray(
            &module, cxcore_System_Int___typeinfo, 3u,
            (struct cxcore_System_Object *)source, 3u);
        assert(snapshot != CX_NULL && snapshot->_length == 3u &&
               snapshot->_data != CX_NULL);
        boxed_values = (cx_ptr *)snapshot->_data;
        assert(*(cx_int *)cx_unbox_value(
                   boxed_values[0], &cxcore_System_Int___typeinfo) == 17);
        assert(*(cx_int *)cx_unbox_value(
                   boxed_values[1], &cxcore_System_Int___typeinfo) == -4);
        assert(*(cx_int *)cx_unbox_value(
                   boxed_values[2], &cxcore_System_Int___typeinfo) == 91);
        cx_gc_collect();
        assert(*(cx_int *)cx_unbox_value(
                   boxed_values[0], &cxcore_System_Int___typeinfo) == 17);
        assert(*(cx_int *)cx_unbox_value(
                   boxed_values[1], &cxcore_System_Int___typeinfo) == -4);
        assert(*(cx_int *)cx_unbox_value(
                   boxed_values[2], &cxcore_System_Int___typeinfo) == 91);
        cx_gc_remove_root(snapshot_root);
        cx_gc_remove_root(source_root);
    }

    for (cx_uint invalid_function_index = 4u;
         invalid_function_index <= 6u; ++invalid_function_index) {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            (void)cxcore_System_Reflection_ModuleInfo_ReadFunctionArray(
                &module, cxcore_System_Int___typeinfo,
                invalid_function_index, CX_NULL, 3u);
            assert(!"a reflected array reader must not return a null result");
        }
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            cxcore_System_InvalidOperationException___typeinfo));
        cx_exception_pop(&frame);
        cx_exception_clear();
    }

    {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            (void)cxcore_System_Reflection_ModuleInfo_GetFunctionArrayElementType(
                &module, cxcore_System_Int___typeinfo, 7u);
            assert(!"a reflected array reader must have an element type");
        }
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            cxcore_System_InvalidOperationException___typeinfo));
        cx_exception_pop(&frame);
        cx_exception_clear();
    }

    const cx_uint unsupported_versions[] = {0u, 2u, 3u, 4u, 5u};
    for (cx_uint index = 0u; index < sizeof(unsupported_versions) / sizeof(unsupported_versions[0]); ++index) {
        descriptor.formatVersion = unsupported_versions[index];
        struct cxcore_System_Reflection_ModuleInfo unsupported = cx_module_info_wrap(&descriptor);
        assert(unsupported._descriptor == CX_NULL);
        assert(unsupported.Name == CX_NULL && unsupported.Types == CX_NULL);
        assert(cxcore_System_Reflection_ModuleInfo_GetGenericArguments(
            &module, cxcore_System_Int___typeinfo)->_length == 0u);
        assert(!cxcore_System_Reflection_ModuleInfo_CanReadFunctionArray(
            &module, cxcore_System_Int___typeinfo, 3u));
    }
}

int main(void) {
    test_module_metadata_format();
    struct cxcore_System_Reflection_ModuleInfo core_module =
        cxcore_System_Reflection_TypeInfo_GetModule(&cxcore_System_Int___typeinfo);
    assert_reflection_string(core_module.Name, "cxcore");
    assert(core_module.Types != CX_NULL && core_module.Types->_length > 0u);
    for (cx_uint module_type_index = 0u; module_type_index < core_module.Types->_length; ++module_type_index) {
        const type_info *module_type = &((const type_info *)core_module.Types->_data)[module_type_index];
        struct cxcore_System_Reflection_ModuleInfo owner = cxcore_System_Reflection_TypeInfo_GetModule(module_type);
        assert_reflection_string(owner.Name, "cxcore");
    }
    type_info array_info = cx_typeof_array(cxcore_System_String___typeinfo);
    struct cxcore_System_Reflection_ModuleInfo array_module =
        cxcore_System_Reflection_TypeInfo_GetModule(&array_info);
    assert_reflection_string(array_module.Name, "cxcore");
    struct cxcore_System_Reflection_ModuleInfo clock_module =
        cxcore_System_Reflection_TypeInfo_GetModule(&cxcore_System_Diagnostics_MonotonicClock___typeinfo);
    assert_reflection_string(clock_module.Name, "cxcore");
    cx_ulong timestamp = cxcore_System_Diagnostics_MonotonicClock_GetMicroseconds();
    assert(cxcore_System_Diagnostics_MonotonicClock_GetMicroseconds() >= timestamp);
    struct test_derived object = {{derived_vtable}};
    type_info collision_type = cxcore_System_Object___typeinfo;
    type_info duplicate_type = cxcore_System_String___typeinfo;
    struct cx_iface_ref interface_reference;
    const struct cx_interface_impl *reflected_interfaces;
    const struct cx_reflection_field *reflected_fields;
    const struct cx_reflection_function *reflected_functions;
    cx_uint count;

    {
        type_info generic_arguments_data[] = {
            cxcore_System_String___typeinfo,
            cxcore_System_Int___typeinfo,
        };
        struct cxcore_System_Collections_Array generic_arguments = {
            ._length = 2u,
            ._data = (cx_ptr)generic_arguments_data,
        };
        const struct cx_reflection_parameter generic_nullable_parameter[] = {
            {
                CX_REFLECTION_PARAMETER_NULLABLE_GENERIC_VALUE |
                    (1u << CX_REFLECTION_PARAMETER_GENERIC_INDEX_SHIFT),
                CX_NULL,
                "value",
                CX_NULL,
            },
        };
        const struct cx_reflection_function generic_nullable_function[] = {
            {
                CX_REFLECTION_FLAG_VISIBILITY_PUBLIC |
                    CX_REFLECTION_FLAG_STATIC,
                CX_REFLECTION_NO_SLOT,
                &cxcore_System_Object___typeinfo,
                "Accept",
                generic_nullable_parameter,
                1u,
            },
        };
        const cx_reflection_invoker generic_nullable_invokers[] = {
            reflection_echo_argument,
        };
        const struct cx_runtime_type_info generic_nullable_runtime = {
            .functions = generic_nullable_function,
            .functionCount = 1u,
            .invokers = generic_nullable_invokers,
        };
        type_info closed_generic_nullable_type = {
            .GenericParams = &generic_arguments,
            .RuntimeTypeInfo = (cx_ptr)&generic_nullable_runtime,
        };
        type_info parameter_type =
            cxcore_System_Reflection_TypeInfo_GetFunctionParameterType(
                &closed_generic_nullable_type, 0u, 0u);
        assert(parameter_type.GenericArity == 1u);
        assert_reflection_string(parameter_type.Name, "Nullable");
        assert_reflection_string(parameter_type.Namespace, "System");

        struct cxcore_System_Collections_Array *arguments =
            cx_array_new(1u, (cx_uint)sizeof(cx_ptr));
        cx_short input_value = 23;
        cx_ptr boxed_input = cx_box_value(
            &input_value, (cx_uint)sizeof(input_value),
            &cxcore_System_Short___typeinfo);
        struct cxcore_System_Nullable invocation_result;
        const struct cxcore_System_Nullable *boxed_nullable;
        assert(arguments != CX_NULL && arguments->_data != CX_NULL);
        cx_gc_store_reference((cx_ptr *)arguments->_data, boxed_input);
        invocation_result =
            cxcore_System_Reflection_TypeInfo_InvokeFunction(
                &closed_generic_nullable_type,
                (struct cxcore_System_Nullable){0}, 0u, arguments);
        boxed_nullable = (const struct cxcore_System_Nullable *)
            cx_unbox_value(cx_nullable_get_reference(&invocation_result),
                           &parameter_type);
        assert(boxed_nullable->_hasValue == 1u &&
               *(const cx_int *)boxed_nullable->_obj == (cx_int)input_value);

        cx_gc_store_reference((cx_ptr *)arguments->_data, CX_NULL);
        invocation_result =
            cxcore_System_Reflection_TypeInfo_InvokeFunction(
                &closed_generic_nullable_type,
                (struct cxcore_System_Nullable){0}, 0u, arguments);
        boxed_nullable = (const struct cxcore_System_Nullable *)
            cx_unbox_value(cx_nullable_get_reference(&invocation_result),
                           &parameter_type);
        assert(boxed_nullable->_hasValue == 0u && boxed_nullable->_obj == CX_NULL);
    }

    cx_register_generic_virtual_method(&echo_int_registration);
    cx_register_generic_virtual_method(&echo_interface_registration);
    cx_register_generic_virtual_method(&echo_int_duplicate_registration);
    cx_register_generic_virtual_method(&echo_int_registration);
    assert(cx_get_generic_virtual_method(
               &derived_type, "Example.Base.Echo`1(T)->T",
               echo_int_type_arguments, 1) ==
           (cx_vtable_function)generic_virtual_echo_int);
    assert(cx_get_generic_virtual_method(
               &derived_type, "Example.Base.Echo`1(T)->T",
               echo_interface_type_arguments, 1) ==
           (cx_vtable_function)generic_virtual_echo_interface);
    assert(cx_get_generic_virtual_method(
               &base_type, "Example.Base.Echo`1(T)->T",
               echo_int_type_arguments, 1) == CX_NULL);
    assert(cx_get_generic_virtual_method(
               &derived_type, "Example.Base.Other`1(T)->T",
               echo_int_type_arguments, 1) == CX_NULL);
    const type_info *array_type = &cxcore_System_Collections_Array___typeinfo;
    collision_type.Hash = cxcore_System_String___typeinfo.Hash;
    collision_type.Name = cxcore_System_String___typeinfo.Name;
    collision_type.Namespace = cxcore_System_String___typeinfo.Namespace;
    collision_type.GenericArity = cxcore_System_String___typeinfo.GenericArity;
    collision_type.GenericParams = cxcore_System_String___typeinfo.GenericParams;
    assert(!cxcore_System_Reflection_TypeInfo_IsSameType(
        &cxcore_System_String___typeinfo, collision_type));
    assert(cxcore_System_Reflection_TypeInfo_IsSameType(
        &cxcore_System_String___typeinfo, duplicate_type));
    assert(array_type->Hash == 0xE0710BB22F195AB4ULL);
    assert_reflection_string(array_type->Name, "Array");
    assert_reflection_string(array_type->Namespace, "System.Collections");
    assert(cx_is_object(&object, &derived_type));
    assert(cx_is_object(&object, &base_type));
    assert(cx_is_object(&object, &interface_type));
    assert(
        cxcore_System_Reflection_TypeInfo_IsAssignableFrom(&base_type, derived_type));
    {
        type_info copied_derived_type;
        cx_reflection_copy_type_info(&copied_derived_type, &derived_type);
        assert(copied_derived_type.BaseType._hasValue == 1u);
        assert(copied_derived_type.BaseType._obj == derived_type.BaseType._obj);
        assert(cxcore_System_Reflection_TypeInfo_IsAssignableFrom(
            &base_type, copied_derived_type));
    }
    assert(cxcore_System_Reflection_TypeInfo_IsAssignableFrom(&interface_type,
                                                                           derived_type));
    assert(
        cxcore_System_Reflection_TypeInfo_IsInBaseTypeChain(&base_type, derived_type));
    assert(!cxcore_System_Reflection_TypeInfo_IsInBaseTypeChain(&interface_type,
                                                                             derived_type));
    assert(cxcore_System_Reflection_TypeInfo_HasRuntimeInterface(&derived_type,
                                                                              interface_type.Hash));
    assert(!cxcore_System_Reflection_TypeInfo_HasRuntimeInterface(&derived_type,
                                                                               base_type.Hash));
    assert(
        !cxcore_System_Reflection_TypeInfo_IsAssignableFrom(&derived_type, base_type));
    assert(!cx_is_object(CX_NULL, &derived_type));
    assert(cx_checked_cast_object(&object, &derived_type) == &object);
    assert(cx_checked_cast_object(CX_NULL, &derived_type) == CX_NULL);
    {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            (void)cx_checked_cast_object(
                &object, &cxcore_System_String___typeinfo);
            assert(0 && "a failed checked cast must throw");
        } else {
            struct cxcore_System_Exception *exception = cx_exception_current();
            struct cxcore_System_Nullable trace_optional;
            struct cxcore_System_String *trace;
            cx_exception_pop(&frame);
            assert(cxcore_System_Exception_Matches(
                exception, cxcore_System_InvalidCastException___typeinfo));
            assert(CX_GET_TYPEINFO(exception).Hash ==
                   cxcore_System_InvalidCastException___typeinfo.Hash);
            trace_optional = cxcore_System_Exception_StackTrace___const_get(exception);
            assert(trace_optional._hasValue);
            trace = (struct cxcore_System_String *)trace_optional._obj;
            assert(trace != CX_NULL &&
                   cxcore_System_String_Length___const_get(trace) != 0u);
            cx_exception_clear();
        }
    }
    assert(cx_safe_cast_object(&object, &base_type) == &object);
    assert(cx_safe_cast_object(&object, &cxcore_System_String___typeinfo) == CX_NULL);
    assert(cx_safe_cast_object(CX_NULL, &derived_type) == CX_NULL);
    struct cx_iface_ref missing = cx_safe_cast_object_to_interface(&object, &base_type);
    assert(missing.vtable == CX_NULL && missing.instance == CX_NULL && missing.owner == CX_NULL);

    interface_reference = cx_checked_cast_object_to_interface(&object, &interface_type);
    assert(interface_reference.instance == &object);
    assert(interface_reference.vtable == interface_vtable);
    assert(cx_is_interface(interface_reference, &derived_type));
    assert(cx_checked_cast_interface(interface_reference, &derived_type) == &object);
    assert(cx_safe_cast_interface(interface_reference, &base_type) == &object);
    assert(cx_safe_cast_interface(interface_reference, &cxcore_System_String___typeinfo) == CX_NULL);
    assert(cx_safe_cast_interface_to_interface(interface_reference, &interface_type).instance == &object);
    missing = cx_safe_cast_interface_to_interface(interface_reference, &base_type);
    assert(missing.vtable == CX_NULL && missing.instance == CX_NULL && missing.owner == CX_NULL);
    assert(cx_checked_cast_interface_to_interface(interface_reference, &interface_type).vtable ==
           interface_vtable);
    assert(cx_checked_cast_object_to_interface(CX_NULL, &interface_type).instance == CX_NULL);

    {
        struct test_derived *heap_object =
            (struct test_derived *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(*heap_object));
        heap_object->__base.vtable = derived_vtable;
        struct cxcore_System_Nullable nullable_object = {
            ._hasValue = 1u,
            ._obj = heap_object,
        };
        struct cxcore_System_Nullable nullable_interface =
            cx_nullable_checked_cast_reference(
                &nullable_object, &derived_type, &interface_type);
        struct cxcore_System_Nullable nullable_base_interface =
            cx_nullable_checked_cast_reference(
                &nullable_interface, &interface_type, &base_interface_type);
        assert(nullable_interface._hasValue == 1u &&
               nullable_interface._obj != CX_NULL);
        assert(nullable_base_interface._hasValue == 1u &&
               nullable_base_interface._obj != CX_NULL);
        const struct cx_iface_ref *converted =
            (const struct cx_iface_ref *)nullable_interface._obj;
        const struct cx_iface_ref *converted_base =
            (const struct cx_iface_ref *)nullable_base_interface._obj;
        struct cxcore_System_Nullable nullable_absent = {0};
        struct cxcore_System_Nullable absent_interface =
            cx_nullable_checked_cast_reference(
                &nullable_absent, &derived_type, &interface_type);
        assert(converted->instance == heap_object);
        assert(converted->vtable == interface_vtable);
        assert(converted->owner == heap_object);
        assert(converted_base->instance == heap_object);
        assert(converted_base->vtable == base_interface_vtable);
        assert(converted_base->owner == heap_object);
        assert(absent_interface._hasValue == 0u &&
               absent_interface._obj == CX_NULL);
    }

    const struct boxed_struct_value initial_value = {17};
    cx_ptr boxed_value = cx_box_value(
        &initial_value, (cx_uint)sizeof(initial_value), &boxed_struct_type);
    struct cx_iface_ref boxed_interface =
        cx_checked_cast_object_to_interface(boxed_value, &interface_type);
    assert(boxed_interface.vtable == boxed_struct_interface_vtable);
    assert(boxed_interface.instance == cx_unbox_value(boxed_value, &boxed_struct_type));
    assert(boxed_interface.owner == boxed_value);
    assert(cx_is_interface(boxed_interface, &interface_type));
    assert(cx_checked_cast_interface(
               boxed_interface, &cxcore_System_Object___typeinfo) == boxed_value);
    cx_int (*boxed_add)(cx_ptr, cx_int) =
        (cx_int (*)(cx_ptr, cx_int))((union cx_vtable_entry *)boxed_interface.vtable)[1].function;
    assert(boxed_add(boxed_interface.instance, 5) == 22);
    assert(((struct boxed_struct_value *)cx_unbox_value(
                boxed_value, &boxed_struct_type))->value == 22);

    reflected_interfaces = cx_reflection_interfaces(&derived_type, &count);
    assert(count == 2 && reflected_interfaces[0].typeInfo == &interface_type &&
           reflected_interfaces[1].typeInfo == &base_interface_type);
    reflected_fields = cx_reflection_fields(&derived_type, &count);
    assert(count == 1 && reflected_fields[0].typeInfo == &base_type);
    assert(reflected_fields[0].name[0] == 'v');
    reflected_functions = cx_reflection_functions(&derived_type, &count);
    assert(count == 1 && reflected_functions[0].slot == 1);
    assert(reflected_functions[0].parameterCount == 1);
    assert(reflected_functions[0].parameters[0].typeInfo == &base_type);
    assert(cx_reflection_fields(CX_NULL, &count) == CX_NULL && count == 0);
    assert(cx_reflection_functions(CX_NULL, &count) == CX_NULL && count == 0);
    assert(derived_type.GenericArity == 1);
    return 0;
}
