#include <string.h>

#include "../src/cxcore.h"

#ifdef _WIN32
#include <windows.h>
#include <stdlib.h>
#endif

int main(int argc, char **argv) {
    struct cxcore_System_Nullable value = {0};

#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif

    if (argc != 2) return 2;
    if (strcmp(argv[1], "invalid-tag") == 0) {
        value._hasValue = 2u;
    } else if (strcmp(argv[1], "absent-with-payload") == 0) {
        value._obj = (cx_ptr)&value;
    } else if (strcmp(argv[1], "present-without-payload") == 0) {
        value._hasValue = CX_TRUE;
    } else {
        return 2;
    }

    (void)cxcore_System_Nullable_HasValue___const_get(&value);
    return 0;
}
