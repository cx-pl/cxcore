#include "../src/cxcore.h"

#ifdef _WIN32
#include <windows.h>
#include <stdlib.h>
#endif

int main(void) {
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    cx_exception_throw(CX_NULL, __FILE__, __LINE__);
}
