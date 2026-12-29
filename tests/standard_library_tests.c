#include <assert.h>
#include <limits.h>
#include <string.h>
#include "../src/cxcore.h"
#include "../include/cxruntime.h"

static cx_ptr reflection_test_return_value;
static const struct cxcore_System_Reflection_TypeInfo *
    reflection_test_nullable_return_type;
CX_STRING_DEF(reflection_test_generic_method_name, "GenericMethod");
static cx_ptr reflection_test_seen_nullable_argument;
static cx_ptr *reflection_test_clear_nullable_source_slot;

static cx_ptr reflection_test_return_configured(
    cx_ptr target, const cx_ptr *arguments, cx_uint argumentCount) {
    (void)target;
    (void)arguments;
    (void)argumentCount;
    return reflection_test_return_value;
}

static cx_ptr reflection_test_return_string_after_collection(
    cx_ptr target, const cx_ptr *arguments, cx_uint argumentCount) {
    static const cx_byte bytes[] = {'r', 'e', 'f', 'l', 'e', 'c', 't', 'e', 'd'};
    struct cxcore_System_String *result;
    (void)target;
    (void)arguments;
    (void)argumentCount;
    result = (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
        (cx_uint)sizeof(*result));
    assert(result != CX_NULL);
    cxcore_System_String___constructor__2(
        result, (cx_uint)sizeof(bytes), (cx_ptr)bytes);
    cx_gc_collect();
    return (cx_ptr)result;
}

static cx_ptr reflection_test_return_nullable_string(
    cx_ptr target, const cx_ptr *arguments, cx_uint argumentCount) {
    static const cx_byte bytes[] = {'n', 'u', 'l', 'l', 'a', 'b', 'l', 'e'};
    struct cxcore_System_String *value;
    struct cxcore_System_Nullable nullableValue;
    (void)target;
    (void)arguments;
    (void)argumentCount;
    assert(reflection_test_nullable_return_type != CX_NULL);
    value = (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
        (cx_uint)sizeof(*value));
    assert(value != CX_NULL);
    cxcore_System_String___constructor__2(
        value, (cx_uint)sizeof(bytes), (cx_ptr)bytes);
    nullableValue = cx_nullable_wrap_payload((cx_ptr)value);
    return cx_box_value(&nullableValue, (cx_uint)sizeof(nullableValue),
                        reflection_test_nullable_return_type);
}

static cx_ptr reflection_test_capture_nullable_argument(
    cx_ptr target, const cx_ptr *arguments, cx_uint argumentCount) {
    (void)target;
    if (argumentCount != 1u || arguments == CX_NULL) return CX_NULL;
    if (reflection_test_clear_nullable_source_slot != CX_NULL) {
        cx_gc_store_reference(reflection_test_clear_nullable_source_slot,
                              CX_NULL);
        reflection_test_clear_nullable_source_slot = CX_NULL;
    }
    cx_gc_collect();
    reflection_test_seen_nullable_argument = arguments[0];
    return CX_NULL;
}

static cx_ptr reflection_test_create_object(void) {
    struct cxcore_System_Object *object =
        (struct cxcore_System_Object *)cxcore_System_Memory_Alloc(
            (cx_uint)sizeof(*object));
    if (object == CX_NULL) return CX_NULL;
    cxcore_System_Object___constructor(object);
    return (cx_ptr)object;
}

static cx_ptr reflection_test_create_nullable_argument_consumer(
    cx_ptr target, const cx_ptr *arguments, cx_uint argumentCount) {
    (void)reflection_test_capture_nullable_argument(
        target, arguments, argumentCount);
    return reflection_test_create_object();
}

static cx_ptr reflection_test_create_null(void) {
    return CX_NULL;
}

static void assert_invalid_reflected_function(
    const struct cx_reflection_function *function, cx_bool getParameterType) {
    struct cxcore_System_Reflection_TypeInfo ownerType = {0};
    struct cx_runtime_type_info runtime = {
        .functions = function,
        .functionCount = 1u,
    };
    struct cx_exception_frame frame;
    ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        if (getParameterType) {
            (void)cxcore_System_Reflection_TypeInfo_GetFunctionParameterType(
                &ownerType, 0u, 0u);
        } else {
            (void)cxcore_System_Reflection_TypeInfo_GetFunction(&ownerType, 0u);
        }
        assert(!"malformed reflected function metadata must throw");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void test_reflection_function_name_does_not_resolve_signature(void) {
    struct cx_reflection_function function = {
        .name = "GenericMethod",
        .returnTypeInfo = CX_NULL,
    };
    struct cx_runtime_type_info runtime = {
        .functions = &function,
        .functionCount = 1u,
    };
    struct cxcore_System_Reflection_TypeInfo owner = {0};
    owner.RuntimeTypeInfo = (cx_ptr)&runtime;
    assert(cxcore_System_String___cx_operator_equal(
        &reflection_test_generic_method_name,
        cxcore_System_Reflection_TypeInfo_GetFunctionName(&owner, 0u)));
}

static void test_reflection_function_info_roots_copied_metadata(void) {
    struct cx_reflection_parameter parameters[] = {
        { 0u, (cx_ptr)&cxcore_System_Int___typeinfo,
          "count", CX_NULL },
    };
    struct cx_reflection_function function = {
        CX_REFLECTION_FLAG_STATIC, CX_REFLECTION_NO_SLOT,
        (cx_ptr)&cxcore_System_String___typeinfo, "RetainedMetadata",
        parameters, 1u,
    };
    struct cx_runtime_type_info runtime = {
        CX_NULL, 0u, CX_NULL, 0u, &function, 1u, CX_NULL, CX_NULL,
    };
    struct cxcore_System_Reflection_TypeInfo owner = {
        .RuntimeTypeInfo = (cx_ptr)&runtime,
    };
    struct cxcore_System_Reflection_FunctionInfo info =
        cxcore_System_Reflection_TypeInfo_GetFunction(&owner, 0u);
    struct cx_gc_root_handle *infoRoot;

    infoRoot = cx_gc_add_root(&info, (cx_uint)sizeof(info));
    assert(infoRoot != CX_NULL);
    assert(info.Name != CX_NULL && info.ReturnType.Name != CX_NULL &&
           info.Params != CX_NULL && info.Params->_length == 1u);

    cx_gc_collect();

    assert(info.Name != CX_NULL &&
           info.Name->_length == sizeof("RetainedMetadata") - 1u &&
           memcmp(info.Name->_data, "RetainedMetadata",
                  sizeof("RetainedMetadata") - 1u) == 0);
    assert(info.ReturnType.Name == cxcore_System_String___typeinfo.Name);
    assert(info.Params->_length == 1u && info.Params->_data != CX_NULL);
    {
        struct cxcore_System_Reflection_FunctionParamInfo *parameter =
            (struct cxcore_System_Reflection_FunctionParamInfo *)info.Params->_data;
        assert(parameter[0].Name != CX_NULL && parameter[0].Name->_length == 5u &&
               memcmp(parameter[0].Name->_data, "count", 5u) == 0);
        assert(parameter[0].Type.Name == cxcore_System_Int___typeinfo.Name);
    }
    cx_gc_remove_root(infoRoot);
}

static void test_reflection_module_generic_arguments_roots_copied_metadata(void) {
    const struct cx_module_info *descriptor = &CXCORE___module_info;
    const struct cx_reflection_generic_entry *entry = CX_NULL;
    const struct cxcore_System_Reflection_TypeInfo *closedType = CX_NULL;
    struct cxcore_System_Reflection_ModuleInfo module;
    struct cxcore_System_Collections_Array *arguments;
    struct cx_gc_root_handle *argumentsRoot;

    assert(descriptor->genericTypes != CX_NULL &&
           descriptor->genericTypeCount != 0u);
    for (cx_uint index = 0u; index < descriptor->genericTypeCount; ++index) {
        const struct cx_reflection_generic_entry *candidate =
            &descriptor->genericTypes[index];
        const struct cxcore_System_Reflection_TypeInfo *candidateType =
            candidate->type == CX_NULL ? CX_NULL : candidate->type();
        if (candidateType != CX_NULL && candidateType->GenericParams == CX_NULL &&
            candidate->argumentCount != 0u && candidate->arguments != CX_NULL) {
            entry = candidate;
            closedType = candidateType;
            break;
        }
    }
    assert(entry != CX_NULL && closedType != CX_NULL);
    module = cx_module_info_wrap(descriptor);
    arguments = cxcore_System_Reflection_ModuleInfo_GetGenericArguments(
        &module, *closedType);
    argumentsRoot = cx_gc_add_root(&arguments, (cx_uint)sizeof(arguments));
    assert(argumentsRoot != CX_NULL && arguments != CX_NULL &&
           arguments->_length == entry->argumentCount &&
           arguments->_data != CX_NULL);

    cx_gc_collect();

    assert(arguments->_length == entry->argumentCount &&
           arguments->_data != CX_NULL);
    for (cx_uint index = 0u; index < arguments->_length; ++index) {
        struct cxcore_System_Reflection_TypeInfo *argumentTypes =
            (struct cxcore_System_Reflection_TypeInfo *)arguments->_data;
        const struct cxcore_System_Reflection_TypeInfo *expected =
            entry->arguments[index] == CX_NULL ? CX_NULL : entry->arguments[index]();
        assert(expected != CX_NULL && argumentTypes[index].Hash == expected->Hash &&
               argumentTypes[index].Name != CX_NULL);
    }
    cx_gc_remove_root(argumentsRoot);
}


static void test_char_utf8_lengths(void) {
    struct cxcore_System_Char value;
    value._value = 'A';
    assert(cxcore_System_Char_NumBytes___const_get(&value) == 1);
    value._value = 0x00A2;
    assert(cxcore_System_Char_NumBytes___const_get(&value) == 2);
    value._value = 0x20AC;
    assert(cxcore_System_Char_NumBytes___const_get(&value) == 3);
    value._value = 0x1F600;
    assert(cxcore_System_Char_NumBytes___const_get(&value) == 4);
    value._value = 0xD800;
    assert(cxcore_System_Char_NumBytes___const_get(&value) == -1);

    value._value = '7';
    assert(cxcore_System_Char_IsDigit___const_get(&value));
    assert(!cxcore_System_Char_IsLetter___const_get(&value));
    assert(!cxcore_System_Char_IsLower___const_get(&value));
    assert(!cxcore_System_Char_IsUpper___const_get(&value));
    assert(cxcore_System_Char_ToLower(&value) == '7');
    assert(cxcore_System_Char_ToUpper(&value) == '7');
    value._value = 'z';
    assert(cxcore_System_Char_IsLower___const_get(&value));
    assert(!cxcore_System_Char_IsUpper___const_get(&value));
    assert(cxcore_System_Char_ToUpper(&value) == 'Z');
    assert(cxcore_System_Char_ToLower(&value) == 'z');
    value._value = 'Q';
    assert(cxcore_System_Char_IsUpper___const_get(&value));
    assert(cxcore_System_Char_ToLower(&value) == 'q');
    assert(cxcore_System_Char_ToUpper(&value) == 'Q');
    value._value = ' ';
    assert(cxcore_System_Char_IsWhiteSpace___const_get(&value));
    value._value = '\t';
    assert(cxcore_System_Char_IsWhiteSpace___const_get(&value));
    value._value = '\r';
    assert(cxcore_System_Char_IsWhiteSpace___const_get(&value));
    value._value = '\n';
    assert(cxcore_System_Char_IsWhiteSpace___const_get(&value));
    value._value = 0x00E9;
    assert(!cxcore_System_Char_IsLetter___const_get(&value));
    assert(cxcore_System_Char_ToUpper(&value) == 0x00E9);
    assert(cxcore_System_Char_ToLower(&value) == 0x00E9);
}

static void test_string_utf8_indexing(void) {
    static const cx_byte utf8[] = {'A', 0xC2, 0xA2, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x98, 0x80};
    struct cxcore_System_String value;
    cxcore_System_String___constructor__2(&value, (cx_uint)sizeof(utf8), (cx_ptr)utf8);
    assert(cxcore_System_String_Length___const_get(&value) == 4);
    assert(cxcore_System_String_Item___const_get(&value, 0) == 'A');
    assert(cxcore_System_String_Item___const_get(&value, 1) == 0xA2);
    assert(cxcore_System_String_Item___const_get(&value, 2) == 0x20AC);
    assert(cxcore_System_String_Item___const_get(&value, 3) == 0x1F600);
    assert(cxcore_System_String_Item___const_get(&value, 4) == -1);

    {
        static const cx_byte same_left[] = {'c', 'x'};
        static const cx_byte same_right[] = {'c', 'x'};
        static const cx_byte different[] = {'c', 'y'};
        struct cxcore_System_String left;
        struct cxcore_System_String right;
        struct cxcore_System_String other;
        cxcore_System_String___constructor__2(
            &left, (cx_uint)sizeof(same_left), (cx_ptr)same_left);
        cxcore_System_String___constructor__2(
            &right, (cx_uint)sizeof(same_right), (cx_ptr)same_right);
        cxcore_System_String___constructor__2(
            &other, (cx_uint)sizeof(different), (cx_ptr)different);

        assert(cxcore_System_String___cx_operator_equal(&left, &right));
        assert(cxcore_System_String___cx_operator_not_equal(&left, &other));
        assert(cxcore_System_String_Equals(
            &left, cx_nullable_wrap_payload((cx_ptr)&right)));
        assert(!cxcore_System_String_Equals(
            &left, cx_nullable_wrap_payload((cx_ptr)&other)));
        assert(!cxcore_System_String_Equals(
            &left, (struct cxcore_System_Nullable){0}));
        assert(!cxcore_System_Object_Equals(
            (const struct cxcore_System_Object *)&left,
            (struct cxcore_System_Nullable){0}));
        assert(cxcore_System_Object_ReferenceEquals(
            (struct cxcore_System_Nullable){0},
            (struct cxcore_System_Nullable){0}));
        assert(!cxcore_System_Object_ReferenceEquals(
            (struct cxcore_System_Nullable){0},
            cx_nullable_wrap_payload((cx_ptr)&left)));
        assert(cxcore_System_String_GetHashCode(&left) ==
               cxcore_System_String_GetHashCode(&right));
        assert(cxcore_System_String_ToString(&left) == &left);
        assert(CX_GET_TYPEINFO(&left).Hash == 0x39E2CB3A11136EA4ULL);
    }

    {
        static const cx_byte left_bytes[] = {'A', 0xE2, 0x82, 0xAC};
        static const cx_byte right_bytes[] = {0xF0, 0x9F, 0x98, 0x80};
        static const cx_byte expected_bytes[] = {'A', 0xE2, 0x82, 0xAC,
                                                 0xF0, 0x9F, 0x98, 0x80};
        struct cxcore_System_String left;
        struct cxcore_System_String right;
        struct cxcore_System_String *joined;

        cxcore_System_String___constructor__2(
            &left, (cx_uint)sizeof(left_bytes), (cx_ptr)left_bytes);
        cxcore_System_String___constructor__2(
            &right, (cx_uint)sizeof(right_bytes), (cx_ptr)right_bytes);
        joined = cxcore_System_String___cx_operator_plus(&left, &right);
        assert(joined->_length == (cx_uint)sizeof(expected_bytes));
        assert(memcmp(joined->_data, expected_bytes, sizeof(expected_bytes)) == 0);
        assert(cxcore_System_String_Length___const_get(joined) == 3);
        cxcore_System_Memory_Free(joined->_data);
        cxcore_System_Memory_Free(joined);
    }

    {
        struct cxcore_System_String *joined;
        joined = cxcore_System_String___cx_operator_plus(CX_NULL, CX_NULL);
        assert(joined->_length == 0);
        assert(joined->_data == CX_NULL);
        cxcore_System_Memory_Free(joined);
    }

    {
        struct cxcore_System_String repeated;
        cxcore_System_String___constructor__3(&repeated, 3, 0x20AC);
        assert(repeated._length == 9);
        assert(cxcore_System_String_Length___const_get(&repeated) == 3);
        assert(cxcore_System_String_Item___const_get(&repeated, 2) == 0x20AC);
        cxcore_System_Memory_Free(repeated._data);
    }

    {
        static const cx_byte invalid[] = {0xF0, 0x80, 0x80, 0x80};
        struct cxcore_System_String malformed;
        cxcore_System_String___constructor__2(&malformed, (cx_uint)sizeof(invalid),
                                                           (cx_ptr)invalid);
        assert(cxcore_System_String_Length___const_get(&malformed) == 4);
        assert(cxcore_System_String_Item___const_get(&malformed, 0) == -1);
    }
}

static void test_math_typed_failures(void) {
    volatile int mode;
    for (mode = 0; mode < 4; ++mode) {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            switch (mode) {
            case 0: (void)cxcore_System_Math_Abs(INT_MIN); break;
            case 1: (void)cxcore_System_Math_Clamp(0, 2, 1); break;
            case 2: (void)cxcore_System_Math_Round__2(1.0f, -1); break;
            default: (void)cxcore_System_Math_Round__4(1.0, 16); break;
            }
            assert(0 && "invalid Math operation must throw");
        }
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            mode == 0 ? cxcore_System_OverflowException___typeinfo
                      : cxcore_System_ArgumentOutOfRangeException___typeinfo));
        cx_exception_pop(&frame);
        cx_exception_clear();
    }
}

static void test_array(void) {
    struct cxcore_System_Collections_Array *array = cx_array_new(3, (cx_uint)sizeof(cx_int));
    cx_int *first = (cx_int *)cx_array_at(array, 0, (cx_uint)sizeof(cx_int));
    cx_int *last = (cx_int *)cx_array_at(array, 2, (cx_uint)sizeof(cx_int));
    assert(array->_length == 3);
    assert(*first == 0 && *last == 0);
    *last = 42;
    assert(*(cx_int *)cx_array_at(array, 2, (cx_uint)sizeof(cx_int)) == 42);
    assert(cx_array_at(array, 3, (cx_uint)sizeof(cx_int)) == CX_NULL);
    assert(cx_array_at(array, 2, 0) == CX_NULL);
    assert(cx_array_at(CX_NULL, 0, (cx_uint)sizeof(cx_int)) == CX_NULL);
    assert(*(cx_int *)cx_array_at_checked(
        array, 2u, (cx_uint)sizeof(cx_int), __FILE__, __LINE__) == 42);
    {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            (void)cx_array_at_checked(
                CX_NULL, 0u, (cx_uint)sizeof(cx_int), __FILE__, __LINE__);
            assert(0 && "checked null array access must throw");
        }
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            cxcore_System_NullReferenceException___typeinfo));
        assert(cxcore_System_Exception_StackTrace___const_get(
            (const struct cxcore_System_Exception *)cx_exception_current())._hasValue);
        cx_exception_pop(&frame);
        cx_exception_clear();
    }
    {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            (void)cx_array_at_checked(
                array, 3u, (cx_uint)sizeof(cx_int), __FILE__, __LINE__);
            assert(0 && "checked out-of-range access must throw");
        }
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            cxcore_System_IndexOutOfRangeException___typeinfo));
        cx_exception_pop(&frame);
        cx_exception_clear();
    }
    {
        struct cxcore_System_Collections_Array *empty = cx_array_new(0, 0);
        assert(empty->_data == CX_NULL);
        assert(cx_array_at(empty, 0, 0) == CX_NULL);
        cxcore_System_Memory_Free(empty);
    }

    cxcore_System_Memory_Free(array->_data);
    cxcore_System_Memory_Free(array);
}

static void test_nullable(void) {
    struct cxcore_System_Nullable nullable = {0};
    struct cx_exception_frame frame;
    cx_int value = 42;
    assert(!cxcore_System_Nullable_HasValue___const_get(&nullable));
    nullable._obj = cxcore_System_Nullable_CreateTypedValueStorage(
        &value, (cx_uint)sizeof(value), &cxcore_System_Int___typeinfo);
    nullable._hasValue = CX_TRUE;
    assert(cxcore_System_Nullable_HasValue___const_get(&nullable));
    assert(*(cx_int *)nullable._obj == value);
    {
        cx_ptr copiedValue = CX_NULL;
        cx_int *storage;
        cxcore_System_Nullable_Value___const_get(&nullable, &copiedValue);
        assert(copiedValue == nullable._obj);
        storage = (cx_int *)cxcore_System_Nullable_CreateTypedValueStorage(
            &value, (cx_uint)sizeof(value), &cxcore_System_Int___typeinfo);
        assert(storage != &value && *storage == value);
        cxcore_System_Memory_Free(storage);
    }
    assert(*(cx_int *)cxcore_System_Nullable_GetValueChecked(
        &nullable, __FILE__, __LINE__) == value);
    nullable._obj = CX_NULL;
    nullable._hasValue = CX_FALSE;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cxcore_System_Nullable_GetValueChecked(
            &nullable, __FILE__, __LINE__);
        assert(!"empty Nullable.Value did not throw");
    } else {
        assert(cx_exception_current() != CX_NULL);
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            cxcore_System_InvalidOperationException___typeinfo));
        cx_exception_pop(&frame);
        cx_exception_clear();
    }
}

static void assert_native_interface_result_rejected(
    struct cx_iface_ref interface_result) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cx_interop_require_nonnull_interface_result(interface_result);
        assert(!"required native interface result accepted an invalid pair");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void test_text_writer_rejects_native_null(void) {
    struct cxcore_System_IO_StringWriter writer = {0};
    struct cx_exception_frame frame;

    cxcore_System_IO_StringWriter___constructor(&writer);
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        cxcore_System_IO_StringWriter_Write__2(&writer, NULL);
        assert(!"StringWriter.Write accepted a native null string");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_ArgumentNullException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();

    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        cxcore_System_IO_TextWriter_Write__3(
            (struct cxcore_System_IO_TextWriter *)&writer, NULL, 0u, 0u);
        assert(!"TextWriter.Write accepted a native null array");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_ArgumentNullException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();

    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cx_interop_require_nonnull_result(CX_NULL);
        assert(!"required native reference result accepted null");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();

    {
        int marker = 0;
        struct cx_iface_ref interfaceResult = {
            (cx_ptr)&marker, (cx_ptr)&marker, CX_NULL};
        assert(cx_interop_require_nonnull_interface_result(interfaceResult).instance ==
               (cx_ptr)&marker);
    }
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        struct cx_iface_ref absentInterface = {CX_NULL, CX_NULL, CX_NULL};
        (void)cx_interop_require_nonnull_interface_result(absentInterface);
        assert(!"required native interface result accepted null");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_InvalidOperationException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();

    {
        int marker = 0;
        struct cx_iface_ref null_vtable = {
            CX_NULL, (cx_ptr)&marker, CX_NULL};
        struct cx_iface_ref null_instance = {
            (cx_ptr)&marker, CX_NULL, CX_NULL};
        assert_native_interface_result_rejected(null_vtable);
        assert_native_interface_result_rejected(null_instance);
    }
}

static void test_interop_required_argument_rejects_null(void) {
    struct cx_exception_frame frame;
    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        cx_interop_require_nonnull_argument(CX_FALSE);
        assert(!"required native argument accepted null");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_ArgumentNullException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void test_generated_entry_rejects_native_nulls(void) {
    struct cxcore_System_IO_DirectoryInfo receiver = {0};
    struct cx_exception_frame frame;

    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cxcore_System_IO_DirectoryInfo_GetFiles__2(
            &receiver, CX_NULL);
        assert(!"generated entry accepted a null required argument");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_ArgumentNullException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();

    cx_exception_push(&frame);
    if (setjmp(frame.environment) == 0) {
        (void)cxcore_System_IO_DirectoryInfo_GetFiles__2(
            CX_NULL, (struct cxcore_System_String *)&receiver);
        assert(!"generated entry accepted a null receiver");
    }
    assert(cxcore_System_Exception_Matches(
        (const struct cxcore_System_Exception *)cx_exception_current(),
        cxcore_System_ArgumentNullException___typeinfo));
    cx_exception_pop(&frame);
    cx_exception_clear();
}

static void test_memory_helpers(void) {
    cx_byte source[3] = {1, 2, 3};
    cx_byte destination[3] = {0, 0, 0};
    cx_int nullableValue = 17;
    cx_byte *block = (cx_byte *)cxcore_System_Memory_Alloc(0);
    assert(block != CX_NULL);
    cxcore_System_Memory_Free(block);
    cxcore_System_Memory_Copy(NULL, NULL, 0);
    cxcore_System_Memory_Copy(destination, source, 3);
    assert(memcmp(destination, source, sizeof(source)) == 0);
    {
        block = (cx_byte *)cxcore_System_Nullable_CreateTypedValueStorage(
            &nullableValue, (cx_uint)sizeof(nullableValue), &cxcore_System_Int___typeinfo);
        assert(*(cx_int *)block == nullableValue);
        cxcore_System_Memory_Free(block);
    }
    block = (cx_byte *)cxcore_System_Memory_Alloc(3);
    block[0] = 9;
    block = (cx_byte *)cxcore_System_Memory_Realloc(block, 8);
    assert(block[0] == 9);
    assert(cxcore_System_Memory_Realloc(block, 0) == CX_NULL);
}

static void test_object_constructor(void) {
    struct cxcore_System_Object value;
    cx_uint fieldCount = 0;
    const struct cx_reflection_field *fields;
    cxcore_System_Object___constructor(&value);
    assert(value.__vtable != CX_NULL);
    assert(value._box == CX_NULL);
    assert(CX_GET_TYPEINFO(&value).Size == sizeof(value));
    fields = cx_reflection_fields(
        &cxcore_System_Object___typeinfo, &fieldCount);
    assert(fieldCount == 1 && strcmp(fields[0].name, "_box") == 0);
}

static void test_public_runtime_constants(void) {
    assert(cxcore_System_Int_MinValue < 0);
    assert(cxcore_System_Int_MaxValue > 0);
    assert(cxcore_System_Bool_FalseString != CX_NULL);
    assert(cxcore_System_Bool_TrueString != CX_NULL);
}

static void test_reflection_function_info(void) {
    const struct cxcore_System_Reflection_TypeInfo *stringType =
        &cxcore_System_String___typeinfo;
    const struct cxcore_System_Reflection_TypeInfo *equalsParameterTypes[] = {
        &cxcore_System_String___typeinfo,
    };
    const struct cx_reflection_function *toString = cx_reflection_find_function(
        stringType, "ToString", 0, CX_NULL);
    const struct cx_reflection_function *equalOperator = cx_reflection_find_function(
        stringType, "__cx_operator_equal", 1, equalsParameterTypes);
    struct cxcore_System_Reflection_FunctionInfo info =
        cx_reflection_get_function_info(toString);
    struct cxcore_System_Reflection_FunctionInfo equalsInfo =
        cx_reflection_get_function_info(equalOperator);
    struct cxcore_System_Reflection_FunctionParamInfo *functionParameter;
    struct cxcore_System_Reflection_FunctionInfo empty =
        cx_reflection_get_function_info(CX_NULL);

    assert(toString != CX_NULL);
    assert(equalOperator != CX_NULL);
    assert(info.Flags == toString->flags);
    assert(info.Offset == toString->slot);
    assert(info.ReturnType.Hash == stringType->Hash);
    assert(info.Name != CX_NULL && info.Name->_length == strlen("ToString"));
    assert(memcmp(info.Name->_data, "ToString", strlen("ToString")) == 0);
    assert(info.Params != CX_NULL && info.Params->_length == 0u);

    assert(equalsInfo.Params != CX_NULL && equalsInfo.Params->_length == 1);
    functionParameter = (struct cxcore_System_Reflection_FunctionParamInfo *)
        cx_array_at((struct cxcore_System_Collections_Array *)equalsInfo.Params,
                    0, (cx_uint)sizeof(*functionParameter));
    assert(functionParameter->Type.Hash == stringType->Hash);
    assert(functionParameter->Name != CX_NULL && functionParameter->Name->_length == strlen("other"));
    assert(memcmp(functionParameter->Name->_data, "other", strlen("other")) == 0);

    assert(empty.Flags == 0 && empty.Offset == 0 && empty.Name == CX_NULL &&
           empty.Params == CX_NULL && empty.ReturnType.Hash == 0);

    {
        struct cx_exception_frame frame;
        cx_exception_push(&frame);
        if (setjmp(frame.environment) == 0) {
            (void)cxcore_System_Reflection_TypeInfo_ConvertValue(CX_NULL, CX_NULL);
            assert(0 && "invalid reflected conversion must throw");
        }
        assert(cxcore_System_Exception_Matches(
            (const struct cxcore_System_Exception *)cx_exception_current(),
            cxcore_System_InvalidCastException___typeinfo));
        cx_exception_pop(&frame);
        cx_exception_clear();
    }

    {
        const struct cx_reflection_function *builder_to_string =
            cx_reflection_find_function(
                &cxcore_System_StringBuilder___typeinfo, "ToString", 0, CX_NULL);
        struct cxcore_System_Reflection_FunctionInfo builder_info =
            cx_reflection_get_function_info(builder_to_string);
        assert(builder_to_string != CX_NULL);
        assert((builder_info.Flags & CX_REFLECTION_FLAG_FUNCTION_NO_ESCAPE) != 0u);
    }

    {
        const struct cxcore_System_Reflection_TypeInfo *convert_parameters[] = {
            &cxcore_System_Object___typeinfo,
        };
        const struct cx_reflection_function *convert_value =
            cx_reflection_find_function(
                &cxcore_System_Reflection_TypeInfo___typeinfo,
                "ConvertValue", 1, convert_parameters);
        assert(convert_value != CX_NULL);
        assert((convert_value->flags & CX_REFLECTION_FLAG_FUNCTION_NO_ESCAPE) != 0u);
    }

    {
        const struct cxcore_System_Reflection_TypeInfo *read_array_parameters[] = {
            &cxcore_System_Reflection_TypeInfo___typeinfo,
            &cxcore_System_UInt___typeinfo,
            &cxcore_System_Object___typeinfo,
            &cxcore_System_UInt___typeinfo,
        };
        const struct cx_reflection_function *read_function_array =
            cx_reflection_find_function(
                &cxcore_System_Reflection_ModuleInfo___typeinfo,
                "ReadFunctionArray", 4, read_array_parameters);
        assert(read_function_array != CX_NULL);
        assert((read_function_array->flags &
                CX_REFLECTION_FLAG_FUNCTION_NO_ESCAPE) != 0u);
    }

    {
        const struct cxcore_System_Reflection_TypeInfo *uint_parameters[] = {
            &cxcore_System_UInt___typeinfo,
        };
        const struct cxcore_System_Reflection_TypeInfo *type_parameters[] = {
            &cxcore_System_Reflection_TypeInfo___typeinfo,
        };
        const struct cxcore_System_Reflection_TypeInfo *type_uint_parameters[] = {
            &cxcore_System_Reflection_TypeInfo___typeinfo,
            &cxcore_System_UInt___typeinfo,
        };
        const struct cx_reflection_function *functions[] = {
            cx_reflection_find_function(
                &cxcore_System_Reflection_ModuleInfo___typeinfo,
                "GetReference", 1, uint_parameters),
            cx_reflection_find_function(
                &cxcore_System_Reflection_ModuleInfo___typeinfo,
                "GetAnnotation", 1, uint_parameters),
            cx_reflection_find_function(
                &cxcore_System_Reflection_ModuleInfo___typeinfo,
                "GetGenericArguments", 1, type_parameters),
            cx_reflection_find_function(
                &cxcore_System_Reflection_ModuleInfo___typeinfo,
                "CanReadFunctionArray", 2, type_uint_parameters),
            cx_reflection_find_function(
                &cxcore_System_Reflection_ModuleInfo___typeinfo,
                "GetFunctionArrayElementType", 2, type_uint_parameters),
        };
        size_t index;
        for (index = 0; index < sizeof(functions) / sizeof(functions[0]); ++index) {
            assert(functions[index] != CX_NULL);
            assert((functions[index]->flags &
                    CX_REFLECTION_FLAG_FUNCTION_NO_ESCAPE) != 0u);
        }
    }

    {
        const struct cxcore_System_Reflection_TypeInfo *type_parameters[] = {
            &cxcore_System_Reflection_TypeInfo___typeinfo,
        };
        const struct cxcore_System_Reflection_TypeInfo *ulong_parameters[] = {
            &cxcore_System_ULong___typeinfo,
        };
        const struct cxcore_System_Reflection_TypeInfo *uint_parameters[] = {
            &cxcore_System_UInt___typeinfo,
        };
        const struct cxcore_System_Reflection_TypeInfo *two_uint_parameters[] = {
            &cxcore_System_UInt___typeinfo,
            &cxcore_System_UInt___typeinfo,
        };
        const struct cxcore_System_Reflection_TypeInfo *object_parameters[] = {
            &cxcore_System_Object___typeinfo,
        };
#define ASSERT_TYPEINFO_NO_ESCAPE(name, count, parameters) do { \
        const struct cx_reflection_function *function = cx_reflection_find_function( \
            &cxcore_System_Reflection_TypeInfo___typeinfo, name, count, parameters); \
        assert(function != CX_NULL); \
        assert((function->flags & CX_REFLECTION_FLAG_FUNCTION_NO_ESCAPE) != 0u); \
    } while (0)
        ASSERT_TYPEINFO_NO_ESCAPE("GetModule", 0, CX_NULL);
        ASSERT_TYPEINFO_NO_ESCAPE("IsAssignableFrom", 1, type_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("IsSameType", 1, type_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("IsInBaseTypeChain", 1, type_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("HasRuntimeInterface", 1, ulong_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("CreateInstance", 0, CX_NULL);
        ASSERT_TYPEINFO_NO_ESCAPE("GetFunction", 1, uint_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("GetFunctionName", 1, uint_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("CanInvokeFunction", 1, uint_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("GetFunctionCount", 0, CX_NULL);
        ASSERT_TYPEINFO_NO_ESCAPE("GetInterfaces", 0, CX_NULL);
        ASSERT_TYPEINFO_NO_ESCAPE("GetFunctionFlags", 1, uint_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("GetFunctionParameterCount", 1, uint_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("GetFunctionParameterType", 2, two_uint_parameters);
        ASSERT_TYPEINFO_NO_ESCAPE("GetEnumerableElementType", 0, CX_NULL);
        ASSERT_TYPEINFO_NO_ESCAPE("IsServiceSequence", 1, object_parameters);
#undef ASSERT_TYPEINFO_NO_ESCAPE
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cxcore_System_Reflection_TypeInfo nullableIntType =
            cx_typeof_nullable(cxcore_System_Int___typeinfo);
        struct cxcore_System_Reflection_TypeInfo nullableStringType =
            cx_typeof_nullable(cxcore_System_String___typeinfo);
        assert(nullableIntType.GenericArity == 1u &&
               nullableIntType.GenericParams != CX_NULL &&
               nullableIntType.GenericParams->_length == 1u &&
               ((struct cxcore_System_Reflection_TypeInfo *)
                    nullableIntType.GenericParams->_data)[0].Hash ==
                    cxcore_System_Int___typeinfo.Hash);
        assert(nullableStringType.GenericArity == 1u &&
               nullableStringType.GenericParams != CX_NULL &&
               nullableStringType.GenericParams->_length == 1u &&
               ((struct cxcore_System_Reflection_TypeInfo *)
                    nullableStringType.GenericParams->_data)[0].Hash ==
                    cxcore_System_String___typeinfo.Hash);
        struct cxcore_System_Reflection_TypeInfo *nullableIntTypeStorage =
            (struct cxcore_System_Reflection_TypeInfo *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(nullableIntType));
        struct cxcore_System_Reflection_TypeInfo *nullableStringTypeStorage =
            (struct cxcore_System_Reflection_TypeInfo *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(nullableStringType));
        struct cxcore_System_Nullable absentNullable = {0};
        cx_long mismatchedIntValue = 17;
        struct cxcore_System_Collections_Array *arguments = cx_array_new(0u, 0u);
        struct cx_reflection_function function = {
            CX_REFLECTION_FLAG_STATIC, CX_REFLECTION_NO_SLOT,
            (cx_ptr)&cxcore_System_String___typeinfo, "RequiredResult",
            CX_NULL, 0u,
        };
        cx_reflection_invoker invokers[] = { reflection_test_return_configured };
        struct cx_runtime_type_info runtime = {
            CX_NULL, 0u, CX_NULL, 0u, &function, 1u, CX_NULL, invokers,
        };

        assert(nullableIntTypeStorage != CX_NULL &&
               nullableStringTypeStorage != CX_NULL);
        cx_reflection_copy_type_info(nullableIntTypeStorage, &nullableIntType);
        cx_reflection_copy_type_info(nullableStringTypeStorage, &nullableStringType);
        ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;
        reflection_test_return_value = CX_NULL;
        {
            struct cx_exception_frame frame;
            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
                assert(!"reflection accepted a null required result");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();
        }

        function.returnTypeInfo = (cx_ptr)&cxcore_System_Int___typeinfo;
        invokers[0] = reflection_test_return_configured;
        reflection_test_return_value = cx_box_value(
            &mismatchedIntValue, (cx_uint)sizeof(mismatchedIntValue),
            &cxcore_System_Long___typeinfo);
        assert(reflection_test_return_value != CX_NULL);
        {
            struct cx_exception_frame frame;
            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
                assert(!"reflection accepted a result with the wrong boxed value type");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();
        }

        function.returnTypeInfo = (cx_ptr)&cxcore_System_IDisposable___typeinfo;
        invokers[0] = reflection_test_return_string_after_collection;
        {
            struct cx_exception_frame frame;
            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
                assert(!"reflection accepted a result that does not implement its interface return type");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();
        }
        invokers[0] = reflection_test_return_configured;
        reflection_test_return_value = cx_box_value(
            &mismatchedIntValue, (cx_uint)sizeof(mismatchedIntValue),
            &cxcore_System_Long___typeinfo);
        assert(reflection_test_return_value != CX_NULL);
        {
            struct cx_exception_frame frame;
            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
                assert(!"reflection accepted a boxed value that does not implement its interface return type");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();
        }

        function.returnTypeInfo = (cx_ptr)&cxcore_System_Object___typeinfo;
        invokers[0] = reflection_test_return_string_after_collection;
        {
            struct cxcore_System_Nullable result =
                cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
            assert(result._hasValue == CX_TRUE && result._obj != CX_NULL);
            assert(CX_GET_TYPEINFO(result._obj).Hash ==
                   cxcore_System_String___typeinfo.Hash);
        }

        function.returnTypeInfo = (cx_ptr)&cxcore_System_Void___typeinfo;
        invokers[0] = reflection_test_return_configured;
        reflection_test_return_value = CX_NULL;
        {
            struct cxcore_System_Nullable result =
                cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
            assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
        }

        function.returnTypeInfo = (cx_ptr)nullableIntTypeStorage;
        reflection_test_return_value = cx_box_value(
            &absentNullable, (cx_uint)sizeof(absentNullable), nullableIntTypeStorage);
        assert(reflection_test_return_value != CX_NULL);
        {
            struct cxcore_System_Nullable result =
                cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
            struct cxcore_System_Nullable *returnedNullable;
            assert(result._hasValue == CX_TRUE && result._obj != CX_NULL);
            assert(cx_boxed_value_type(result._obj)->Hash == nullableIntTypeStorage->Hash);
            returnedNullable = (struct cxcore_System_Nullable *)cx_unbox_value(
                result._obj, nullableIntTypeStorage);
            assert(returnedNullable->_hasValue == CX_FALSE &&
                   returnedNullable->_obj == CX_NULL);
        }

        function.returnTypeInfo = (cx_ptr)nullableStringTypeStorage;
        reflection_test_return_value = cx_box_value(
            &absentNullable, (cx_uint)sizeof(absentNullable),
            nullableStringTypeStorage);
        assert(reflection_test_return_value != CX_NULL);
        {
            struct cxcore_System_Nullable result =
                cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
            struct cxcore_System_Nullable *returnedNullable;
            assert(result._hasValue == CX_TRUE && result._obj != CX_NULL);
            assert(cx_boxed_value_type(result._obj)->Hash ==
                   nullableStringTypeStorage->Hash);
            returnedNullable = (struct cxcore_System_Nullable *)cx_unbox_value(
                result._obj, nullableStringTypeStorage);
            assert(returnedNullable->_hasValue == CX_FALSE &&
                   returnedNullable->_obj == CX_NULL);
        }

        function.flags = CX_REFLECTION_FLAG_STATIC;
        function.returnTypeInfo = (cx_ptr)&cxcore_System_String___typeinfo;
        invokers[0] = reflection_test_return_string_after_collection;
        {
            struct cxcore_System_Nullable result =
                cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 },
                    0u, arguments);
            struct cxcore_System_String *returnedString;
            assert(result._hasValue == CX_TRUE && result._obj != CX_NULL);
            cx_gc_collect();
            returnedString = (struct cxcore_System_String *)result._obj;
            assert(returnedString->_length == 9u &&
                   memcmp(returnedString->_data, "reflected", 9u) == 0);
        }
        function.returnTypeInfo = (cx_ptr)nullableStringTypeStorage;
        reflection_test_nullable_return_type = nullableStringTypeStorage;
        invokers[0] = reflection_test_return_nullable_string;
        {
            struct cxcore_System_Nullable result =
                cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 },
                    0u, arguments);
            struct cxcore_System_Nullable *returnedNullable;
            struct cxcore_System_String *returnedString;
            assert(result._hasValue == CX_TRUE && result._obj != CX_NULL);
            cx_gc_collect();
            returnedNullable = (struct cxcore_System_Nullable *)cx_unbox_value(
                result._obj, nullableStringTypeStorage);
            assert(returnedNullable->_hasValue == CX_TRUE &&
                   returnedNullable->_obj != CX_NULL);
            returnedString = (struct cxcore_System_String *)
                returnedNullable->_obj;
            assert(returnedString->_length == 8u &&
                   memcmp(returnedString->_data, "nullable", 8u) == 0);
        }
        reflection_test_nullable_return_type = CX_NULL;
        invokers[0] = reflection_test_return_configured;

        function.flags |= CX_REFLECTION_FLAG_FUNCTION_CONSTRUCTOR;
        function.returnTypeInfo = (cx_ptr)&cxcore_System_Void___typeinfo;
        reflection_test_return_value = CX_NULL;
        {
            struct cx_exception_frame frame;
            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_InvokeFunction(
                    &ownerType, (struct cxcore_System_Nullable){ 0 }, 0u, arguments);
                assert(!"reflection accepted a constructor without a result");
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
                (void)cxcore_System_Reflection_TypeInfo_InvokeConstructor(
                    &ownerType, 0u, arguments);
                assert(!"reflection constructor returned no created instance");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();
        }
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cxcore_System_Reflection_TypeInfo nullableStringType =
            cx_typeof_nullable(cxcore_System_String___typeinfo);
        struct cxcore_System_Reflection_TypeInfo *nullableStringTypeStorage =
            (struct cxcore_System_Reflection_TypeInfo *)
                cxcore_System_Memory_Alloc((cx_uint)sizeof(nullableStringType));
        struct cx_reflection_parameter parameter = {
            CX_REFLECTION_PARAMETER_NULLABLE_REFERENCE,
            (cx_ptr)&cxcore_System_String___typeinfo, "value",
            CX_NULL,
        };
        struct cx_reflection_function function = {
            CX_REFLECTION_FLAG_FUNCTION_CONSTRUCTOR, CX_REFLECTION_NO_SLOT,
            (cx_ptr)&ownerType, "NullableArgumentConstructor",
            &parameter, 1u,
        };
        cx_reflection_invoker invokers[] = {
            reflection_test_create_nullable_argument_consumer,
        };
        struct cx_runtime_type_info runtime = {
            CX_NULL, 0u, CX_NULL, 0u, &function, 1u, CX_NULL, invokers,
        };
        struct cxcore_System_Collections_Array *arguments =
            cx_array_new(1u, (cx_uint)sizeof(cx_ptr));
        static const cx_byte bytes[] = {
            'c', 'o', 'n', 's', 't', 'r', 'u', 'c', 't', 'o', 'r'
        };
        struct cxcore_System_String *value =
            (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(*value));
        struct cxcore_System_Nullable nullableValue = {0};
        cx_ptr boxedNullable;
        struct cxcore_System_Nullable created;

        assert(nullableStringTypeStorage != CX_NULL && arguments != CX_NULL &&
               value != CX_NULL);
        cx_reflection_copy_type_info(nullableStringTypeStorage,
                                     &nullableStringType);
        cxcore_System_String___constructor__2(
            value, (cx_uint)sizeof(bytes), (cx_ptr)bytes);
        nullableValue = cx_nullable_wrap_payload((cx_ptr)value);
        boxedNullable = cx_box_value(
            &nullableValue, (cx_uint)sizeof(nullableValue),
            nullableStringTypeStorage);
        assert(boxedNullable != CX_NULL);
        cx_gc_store_reference((cx_ptr *)arguments->_data, boxedNullable);
        ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;
        reflection_test_clear_nullable_source_slot =
            (cx_ptr *)arguments->_data;
        value = CX_NULL;
        nullableValue = (struct cxcore_System_Nullable){0};
        boxedNullable = CX_NULL;
        reflection_test_seen_nullable_argument = CX_NULL;

        created = cxcore_System_Reflection_TypeInfo_InvokeConstructor(
            &ownerType, 0u, arguments);
        assert(created._hasValue == CX_TRUE && created._obj != CX_NULL);
        assert(reflection_test_seen_nullable_argument != CX_NULL);
        assert(((struct cxcore_System_String *)
                    reflection_test_seen_nullable_argument)->_length ==
               (cx_uint)sizeof(bytes));
        assert(memcmp(((struct cxcore_System_String *)
                           reflection_test_seen_nullable_argument)->_data,
                      bytes, sizeof(bytes)) == 0);

        {
            static const cx_byte constructorNameBytes[] = {
                'N', 'u', 'l', 'l', 'a', 'b', 'l', 'e', 'A', 'r', 'g', 'u',
                'm', 'e', 'n', 't', 'C', 'o', 'n', 's', 't', 'r', 'u', 'c',
                't', 'o', 'r'
            };
            struct cxcore_System_String constructorName = {0};
            struct cxcore_System_Nullable invoked;

            cxcore_System_String___constructor__2(
                &constructorName, (cx_uint)sizeof(constructorNameBytes),
                (cx_ptr)constructorNameBytes);
            value = (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(*value));
            assert(value != CX_NULL);
            cxcore_System_String___constructor__2(
                value, (cx_uint)sizeof(bytes), (cx_ptr)bytes);
            nullableValue = cx_nullable_wrap_payload((cx_ptr)value);
            boxedNullable = cx_box_value(
                &nullableValue, (cx_uint)sizeof(nullableValue),
                nullableStringTypeStorage);
            assert(boxedNullable != CX_NULL);
            cx_gc_store_reference((cx_ptr *)arguments->_data, boxedNullable);
            reflection_test_clear_nullable_source_slot =
                (cx_ptr *)arguments->_data;
            value = CX_NULL;
            nullableValue = (struct cxcore_System_Nullable){0};
            boxedNullable = CX_NULL;
            reflection_test_seen_nullable_argument = CX_NULL;

            invoked = cxcore_System_Reflection_TypeInfo_Invoke(
                &ownerType, (struct cxcore_System_Nullable){0},
                &constructorName, arguments);
            assert(invoked._hasValue == CX_TRUE && invoked._obj != CX_NULL);
            assert(reflection_test_seen_nullable_argument != CX_NULL);
            assert(((struct cxcore_System_String *)
                        reflection_test_seen_nullable_argument)->_length ==
                   (cx_uint)sizeof(bytes));
            assert(memcmp(((struct cxcore_System_String *)
                               reflection_test_seen_nullable_argument)->_data,
                          bytes, sizeof(bytes)) == 0);
        }
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cxcore_System_Reflection_TypeInfo nullableStringType =
            cx_typeof_nullable(cxcore_System_String___typeinfo);
        struct cxcore_System_Reflection_TypeInfo *nullableStringTypeStorage =
            (struct cxcore_System_Reflection_TypeInfo *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(nullableStringType));
        struct cx_reflection_parameter parameter = {
            CX_REFLECTION_PARAMETER_NULLABLE_REFERENCE,
            (cx_ptr)&cxcore_System_String___typeinfo,
            "value",
            CX_NULL,
        };
        struct cx_reflection_function function = {
            CX_REFLECTION_FLAG_STATIC,
            CX_REFLECTION_NO_SLOT,
            (cx_ptr)&cxcore_System_Void___typeinfo,
            "AcceptNullableString",
            &parameter,
            1u,
        };
        cx_reflection_invoker invokers[] = {
            reflection_test_capture_nullable_argument,
        };
        struct cx_runtime_type_info runtime = {
            CX_NULL, 0u, CX_NULL, 0u, &function, 1u, CX_NULL, invokers,
        };
        struct cxcore_System_Collections_Array *arguments =
            cx_array_new(1u, (cx_uint)sizeof(cx_ptr));
        static const cx_byte bytes[] = {'n', 'u', 'l', 'l', 'a', 'b', 'l', 'e'};
        struct cxcore_System_String *value =
            (struct cxcore_System_String *)cxcore_System_Memory_Alloc(
                (cx_uint)sizeof(*value));
        struct cxcore_System_Nullable nullableValue = {0};
        struct cxcore_System_Nullable result;
        cx_ptr boxedNullable;

        assert(nullableStringTypeStorage != CX_NULL && arguments != CX_NULL &&
               value != CX_NULL);
        cx_reflection_copy_type_info(nullableStringTypeStorage,
                                     &nullableStringType);
        cxcore_System_String___constructor__2(
            value, (cx_uint)sizeof(bytes), (cx_ptr)bytes);
        ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;

        cx_gc_store_reference((cx_ptr *)arguments->_data, CX_NULL);
        reflection_test_seen_nullable_argument = (cx_ptr)1;
        result = cxcore_System_Reflection_TypeInfo_InvokeFunction(
            &ownerType, (struct cxcore_System_Nullable){0}, 0u, arguments);
        assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
        assert(reflection_test_seen_nullable_argument == CX_NULL);

        cx_gc_store_reference((cx_ptr *)arguments->_data, (cx_ptr)value);
        reflection_test_seen_nullable_argument = CX_NULL;
        result = cxcore_System_Reflection_TypeInfo_InvokeFunction(
            &ownerType, (struct cxcore_System_Nullable){0}, 0u, arguments);
        assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
        assert(reflection_test_seen_nullable_argument == (cx_ptr)value);

        boxedNullable = cx_box_value(
            &nullableValue, (cx_uint)sizeof(nullableValue),
            nullableStringTypeStorage);
        assert(boxedNullable != CX_NULL);
        cx_gc_store_reference((cx_ptr *)arguments->_data, boxedNullable);
        reflection_test_seen_nullable_argument = (cx_ptr)1;
        result = cxcore_System_Reflection_TypeInfo_InvokeFunction(
            &ownerType, (struct cxcore_System_Nullable){0}, 0u, arguments);
        assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
        assert(reflection_test_seen_nullable_argument == CX_NULL);

        nullableValue = cx_nullable_wrap_payload((cx_ptr)value);
        boxedNullable = cx_box_value(
            &nullableValue, (cx_uint)sizeof(nullableValue),
            nullableStringTypeStorage);
        assert(boxedNullable != CX_NULL);
        cx_gc_store_reference((cx_ptr *)arguments->_data, boxedNullable);
        /* Reflection adapts Nullable<string> into a separate argument array.
           Clear the caller-owned source slot in the invoker before its forced
           collection so this assertion exercises the adapted array's root. */
        reflection_test_clear_nullable_source_slot =
            (cx_ptr *)arguments->_data;
        value = CX_NULL;
        nullableValue = (struct cxcore_System_Nullable){0};
        boxedNullable = CX_NULL;
        reflection_test_seen_nullable_argument = CX_NULL;
        result = cxcore_System_Reflection_TypeInfo_InvokeFunction(
            &ownerType, (struct cxcore_System_Nullable){0}, 0u, arguments);
        assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
        assert(reflection_test_seen_nullable_argument != CX_NULL);
        assert(((struct cxcore_System_String *)
                    reflection_test_seen_nullable_argument)->_length ==
               (cx_uint)sizeof(bytes));
        assert(memcmp(((struct cxcore_System_String *)
                           reflection_test_seen_nullable_argument)->_data,
                      bytes, sizeof(bytes)) == 0);

        {
            struct cxcore_System_Reflection_TypeInfo nullableIntType =
                cx_typeof_nullable(cxcore_System_Int___typeinfo);
            struct cxcore_System_Reflection_TypeInfo *nullableIntTypeStorage =
                (struct cxcore_System_Reflection_TypeInfo *)
                    cxcore_System_Memory_Alloc((cx_uint)sizeof(nullableIntType));
            struct cxcore_System_Nullable *adaptedNullable;
            cx_int intValue = 42;
            cx_ptr boxedInt;

            assert(nullableIntTypeStorage != CX_NULL);
            cx_reflection_copy_type_info(nullableIntTypeStorage,
                                         &nullableIntType);
            parameter.flags = 0u;
            parameter.typeInfo = (cx_ptr)nullableIntTypeStorage;
            function.name = "AcceptNullableInt";

            cx_gc_store_reference((cx_ptr *)arguments->_data, CX_NULL);
            reflection_test_seen_nullable_argument = CX_NULL;
            result = cxcore_System_Reflection_TypeInfo_InvokeFunction(
                &ownerType, (struct cxcore_System_Nullable){0}, 0u, arguments);
            assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
            assert(reflection_test_seen_nullable_argument != CX_NULL);
            assert(cx_boxed_value_type(
                       reflection_test_seen_nullable_argument)->Hash ==
                   nullableIntTypeStorage->Hash);
            adaptedNullable = (struct cxcore_System_Nullable *)cx_unbox_value(
                reflection_test_seen_nullable_argument, nullableIntTypeStorage);
            assert(adaptedNullable->_hasValue == CX_FALSE &&
                   adaptedNullable->_obj == CX_NULL);

            boxedInt = cx_box_value(
                &intValue, (cx_uint)sizeof(intValue),
                &cxcore_System_Int___typeinfo);
            assert(boxedInt != CX_NULL);
            cx_gc_store_reference((cx_ptr *)arguments->_data, boxedInt);
            reflection_test_clear_nullable_source_slot =
                (cx_ptr *)arguments->_data;
            boxedInt = CX_NULL;
            reflection_test_seen_nullable_argument = CX_NULL;
            result = cxcore_System_Reflection_TypeInfo_InvokeFunction(
                &ownerType, (struct cxcore_System_Nullable){0}, 0u, arguments);
            assert(result._hasValue == CX_FALSE && result._obj == CX_NULL);
            assert(reflection_test_seen_nullable_argument != CX_NULL);
            assert(cx_boxed_value_type(
                       reflection_test_seen_nullable_argument)->Hash ==
                   nullableIntTypeStorage->Hash);
            adaptedNullable = (struct cxcore_System_Nullable *)cx_unbox_value(
                reflection_test_seen_nullable_argument, nullableIntTypeStorage);
            assert(adaptedNullable->_hasValue == CX_TRUE &&
                   adaptedNullable->_obj != CX_NULL &&
                   *(cx_int *)adaptedNullable->_obj == intValue);

            {
                cx_long outOfRange = (cx_long)INT32_MAX + 1;
                cx_ptr boxedLong = cx_box_value(
                    &outOfRange, (cx_uint)sizeof(outOfRange),
                    &cxcore_System_Long___typeinfo);
                struct cx_exception_frame frame;

                assert(boxedLong != CX_NULL);
                cx_gc_store_reference((cx_ptr *)arguments->_data, boxedLong);
                cx_exception_push(&frame);
                if (setjmp(frame.environment) == 0) {
                    (void)cxcore_System_Reflection_TypeInfo_InvokeFunction(
                        &ownerType,
                        (struct cxcore_System_Nullable){0}, 0u, arguments);
                    assert(!"reflection converted an out-of-range nullable argument");
                }
                assert(cxcore_System_Exception_Matches(
                    (const struct cxcore_System_Exception *)
                        cx_exception_current(),
                    cxcore_System_InvalidCastException___typeinfo));
                cx_exception_pop(&frame);
                cx_exception_clear();
            }
        }
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cx_runtime_type_info runtime = {
            CX_NULL, 0u, CX_NULL, 0u, CX_NULL, 0u,
            reflection_test_create_object, CX_NULL,
        };
        struct cxcore_System_Nullable created;
        cx_ptr createdReference;

        created = cxcore_System_Reflection_TypeInfo_CreateInstance(&ownerType);
        assert(created._hasValue == CX_FALSE && created._obj == CX_NULL);

        ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;
        runtime.createInstance = CX_NULL;
        created = cxcore_System_Reflection_TypeInfo_CreateInstance(&ownerType);
        assert(created._hasValue == CX_FALSE && created._obj == CX_NULL);

        runtime.createInstance = reflection_test_create_null;
        created = cxcore_System_Reflection_TypeInfo_CreateInstance(&ownerType);
        assert(created._hasValue == CX_FALSE && created._obj == CX_NULL);

        runtime.createInstance = reflection_test_create_object;
        created = cxcore_System_Reflection_TypeInfo_CreateInstance(&ownerType);
        createdReference = cx_nullable_get_reference(&created);
        assert(created._hasValue == CX_TRUE && createdReference != CX_NULL);

        cx_gc_collect();

        assert(cx_nullable_get_reference(&created) == createdReference);
        assert(CX_GET_TYPEINFO(createdReference).Hash ==
               cxcore_System_Object___typeinfo.Hash);
    }

    {
        struct cxcore_System_Nullable created =
            cxcore_System_Reflection_TypeInfo_CreateInstance(
                &cxcore_System_Int___typeinfo);
        cx_ptr boxedInteger = cx_nullable_get_reference(&created);
        assert(created._hasValue == CX_TRUE && boxedInteger != CX_NULL);
        assert(cx_boxed_value_type(boxedInteger)->Hash ==
               cxcore_System_Int___typeinfo.Hash);

        cx_gc_collect();

        assert(cx_nullable_get_reference(&created) == boxedInteger);
        assert(*(cx_int *)cx_unbox_value(
                   boxedInteger, &cxcore_System_Int___typeinfo) == 0);
    }

    {
        struct cxcore_System_Reflection_ModuleInfo module =
            cxcore_System_Reflection_TypeInfo_GetModule(
                &cxcore_System_Object___typeinfo);
        struct cx_gc_root_handle *moduleRoot = cx_gc_add_root(
            &module, (cx_uint)sizeof(module));
        assert(module.Name != CX_NULL && module.Types != CX_NULL &&
               module.Types->_length != 0u && module.Types->_data != CX_NULL);
        cx_gc_collect();
        assert(module.Name != CX_NULL && module.Name->_length != 0u &&
               module.Types != CX_NULL && module.Types->_length != 0u &&
               ((struct cxcore_System_Reflection_TypeInfo *)
                    module.Types->_data)[0].Name != CX_NULL);
        cx_gc_remove_root(moduleRoot);
    }

    {
        struct cxcore_System_Reflection_ModuleInfo module = {0};
        struct cxcore_System_Collections_Array *genericArguments =
            cxcore_System_Reflection_ModuleInfo_GetGenericArguments(
                &module, cxcore_System_Object___typeinfo);
        struct cx_gc_root_handle *genericArgumentsRoot = cx_gc_add_root(
            &genericArguments, (cx_uint)sizeof(genericArguments));
        assert(genericArguments != CX_NULL && genericArguments->_length == 0u);
        cx_gc_collect();
        assert(genericArguments != CX_NULL && genericArguments->_length == 0u);
        cx_gc_remove_root(genericArgumentsRoot);
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cxcore_System_Collections_Array *interfaceTypes;
        struct cx_gc_root_handle *interfaceTypesRoot;

        interfaceTypes = cxcore_System_Reflection_TypeInfo_GetInterfaces(
            &ownerType);
        assert(interfaceTypes != CX_NULL && interfaceTypes->_length == 0u);
        interfaceTypesRoot = cx_gc_add_root(&interfaceTypes,
            (cx_uint)sizeof(interfaceTypes));
        cx_gc_collect();
        assert(interfaceTypes != CX_NULL && interfaceTypes->_length == 0u);
        cx_gc_remove_root(interfaceTypesRoot);
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cx_interface_impl interfaces[] = {
            { &cxcore_System_String___typeinfo, CX_NULL },
        };
        struct cx_runtime_type_info runtime = {
            interfaces, 1u, CX_NULL, 0u, CX_NULL, 0u, CX_NULL, CX_NULL,
        };
        struct cxcore_System_Collections_Array *interfaceTypes;
        struct cxcore_System_Reflection_TypeInfo *copiedType;
        struct cx_gc_root_handle *interfaceTypesRoot;
        ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;

        interfaceTypes = cxcore_System_Reflection_TypeInfo_GetInterfaces(
            &ownerType);
        assert(interfaceTypes != CX_NULL && interfaceTypes->_length == 1u &&
               interfaceTypes->_data != CX_NULL);
        copiedType = (struct cxcore_System_Reflection_TypeInfo *)
            interfaceTypes->_data;
        assert(copiedType[0].Hash == cxcore_System_String___typeinfo.Hash);
        interfaceTypesRoot = cx_gc_add_root(&interfaceTypes,
            (cx_uint)sizeof(interfaceTypes));

        cx_gc_collect();

        assert(interfaceTypes->_length == 1u &&
               copiedType[0].Hash == cxcore_System_String___typeinfo.Hash &&
               copiedType[0].Name != CX_NULL);
        cx_gc_remove_root(interfaceTypesRoot);
    }

    {
        struct cxcore_System_Reflection_TypeInfo ownerType = {0};
        struct cx_interface_impl missingType[] = {{CX_NULL, CX_NULL}};
        const cx_reflection_invoker invokers[] = {
            reflection_test_return_configured,
        };
        struct cx_runtime_type_info runtime = {
            .interfaceCount = 1u,
        };
        ownerType.RuntimeTypeInfo = (cx_ptr)&runtime;
        for (volatile cx_uint malformedKind = 0u;
            malformedKind < 2u; ++malformedKind) {
            struct cx_exception_frame frame;
            if (malformedKind != 0u) runtime.interfaces = missingType;
            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_GetInterfaces(
                    &ownerType);
                assert(!"malformed interface metadata must throw");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();

            cx_exception_push(&frame);
            if (setjmp(frame.environment) == 0) {
                (void)cxcore_System_Reflection_TypeInfo_HasRuntimeInterface(
                    &ownerType, cxcore_System_String___typeinfo.Hash);
                assert(!"interface checks must reject malformed metadata");
            }
            assert(cxcore_System_Exception_Matches(
                (const struct cxcore_System_Exception *)cx_exception_current(),
                cxcore_System_InvalidOperationException___typeinfo));
            cx_exception_pop(&frame);
            cx_exception_clear();
        }
        runtime.interfaceCount = 0u;
        runtime.functionCount = 1u;
        runtime.invokers = invokers;
        assert(!cxcore_System_Reflection_TypeInfo_CanInvokeFunction(
            &ownerType, 0u));
    }

    {
        struct cx_reflection_function function = {
            .name = "valid",
            .returnTypeInfo = (cx_ptr)&cxcore_System_Void___typeinfo,
        };
        struct cx_reflection_parameter parameter = {
            .typeInfo = (cx_ptr)&cxcore_System_Int___typeinfo,
            .name = "value",
        };
        function.parameterCount = 1u;
        function.parameters = &parameter;

        function.name = CX_NULL;
        assert_invalid_reflected_function(&function, CX_FALSE);
        function.name = "valid";
        function.returnTypeInfo = CX_NULL;
        assert_invalid_reflected_function(&function, CX_FALSE);
        function.returnTypeInfo = (cx_ptr)&cxcore_System_Void___typeinfo;
        function.parameters = CX_NULL;
        assert_invalid_reflected_function(&function, CX_FALSE);
        function.parameters = &parameter;

        parameter.typeInfo = CX_NULL;
        assert_invalid_reflected_function(&function, CX_FALSE);
        assert_invalid_reflected_function(&function, CX_TRUE);
        parameter.typeInfo = (cx_ptr)&cxcore_System_Int___typeinfo;
        parameter.name = CX_NULL;
        assert_invalid_reflected_function(&function, CX_FALSE);
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        return 2;
    }
    if (strcmp(argv[1], "array") == 0)
        test_array();
    else if (strcmp(argv[1], "char") == 0)
        test_char_utf8_lengths();
    else if (strcmp(argv[1], "memory") == 0)
        test_memory_helpers();
    else if (strcmp(argv[1], "math_typed") == 0)
        test_math_typed_failures();
    else if (strcmp(argv[1], "nullable") == 0)
        test_nullable();
    else if (strcmp(argv[1], "null_boundary") == 0) {
        test_text_writer_rejects_native_null();
        test_interop_required_argument_rejects_null();
        test_generated_entry_rejects_native_nulls();
    }
    else if (strcmp(argv[1], "object") == 0) {
        test_object_constructor();
        test_public_runtime_constants();
    } else if (strcmp(argv[1], "string") == 0)
        test_string_utf8_indexing();
    else if (strcmp(argv[1], "reflection") == 0) {
        test_reflection_function_name_does_not_resolve_signature();
        test_reflection_function_info_roots_copied_metadata();
        test_reflection_module_generic_arguments_roots_copied_metadata();
        test_reflection_function_info();
    } else
        return 2;
    return 0;
}
