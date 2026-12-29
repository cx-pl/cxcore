#include <stddef.h>

#include "../src/cxcore.h"
#include "../src/cxthreading.h"
#include "../platform/common/cxarena.h"

int main(int argc, char **argv) {
    struct cx_arena *arena;
    struct cx_arena_scope scope;
    struct cxcore_System_Threading_Tasks_Task *task;
    struct cxcore_System_Reflection_TypeInfo closedTaskType;
    struct cxcore_System_Reflection_TypeInfo genericArgument;
    struct cxcore_System_Collections_Array genericArguments;
    union cx_vtable_entry taskVtable[1];
    cx_ptr scoped_result;

    (void)argc;
    (void)argv;
    task = cxcore_System_Memory_Alloc((cx_uint)sizeof(*task));
    if (task == NULL) return 2;
    cxcore_System_Threading_Tasks_Task___constructor__2(task);
    genericArgument = cxcore_System_Object___typeinfo;
    genericArguments._length = 1u;
    genericArguments._data = (cx_ptr)&genericArgument;
    closedTaskType = cxcore_System_Threading_Tasks_Task___typeinfo;
    closedTaskType.GenericParams = &genericArguments;
    taskVtable[0].data = (cx_ptr)&closedTaskType;
    task->__base.__vtable = taskVtable;
    arena = cx_arena_create(4096u, 4096u, CX_TRUE);
    if (arena == NULL) return 3;
    cx_arena_enter(arena, &scope);
    scoped_result = cx_arena_allocate_current(sizeof(cx_uint), sizeof(cx_uint));
    if (scoped_result == NULL) return 4;

    // A closed Task<Object> must reject an arena object reference in its
    // durable result slot.
    struct cxcore_System_Nullable result =
        cx_nullable_create_generic_value(task, 0u, scoped_result);
    (void)cx_nullable_assign((cx_ptr)&task->_result, &result);
    return 5;
}
