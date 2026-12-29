#include <stdint.h>
#include <string.h>

#include "../src/cxcore.h"

typedef void (*cx_test_function)(void);

static void cx_test_target(void) {}

int main(int argc, char **argv) {
    union {
        uintptr_t bits;
        cx_test_function function;
    } symbol = {0};
    size_t symbol_size = sizeof(symbol.function);

    if (argc != 2) return 2;
    if (strcmp(argv[1], "valid") == 0) {
        symbol.function = cx_test_target;
    } else if (strcmp(argv[1], "null") == 0) {
        symbol.bits = (uintptr_t)0;
    } else if (strcmp(argv[1], "sentinel-1") == 0) {
        symbol.bits = (uintptr_t)1;
    } else if (strcmp(argv[1], "sentinel-2") == 0) {
        symbol.bits = (uintptr_t)2;
    } else if (strcmp(argv[1], "sentinel-3") == 0) {
        symbol.bits = (uintptr_t)3;
    } else if (strcmp(argv[1], "max-address") == 0) {
        symbol.bits = UINTPTR_MAX;
    } else if (strcmp(argv[1], "short-size") == 0) {
        symbol.function = cx_test_target;
        --symbol_size;
    } else if (strcmp(argv[1], "long-size") == 0) {
        symbol.function = cx_test_target;
        ++symbol_size;
    } else {
        return 2;
    }

    cx_interop_symbol_require(&symbol.function, symbol_size);
    return 0;
}
