#ifndef __CX_STDLIB_PLATFORM_H__
#define __CX_STDLIB_PLATFORM_H__

#include <stddef.h>
#include <stdint.h>

#ifndef EXIT_SUCCESS
#define EXIT_SUCCESS 0
#endif
#ifndef EXIT_FAILURE
#define EXIT_FAILURE 1
#endif

#if defined(_MSC_VER)
#include <corecrt_malloc.h>
#else
// This compatibility header shadows the CRT header on generated-C include
// paths. Keep the allocation declarations used by native integrations visible.
void *malloc(size_t size);
void free(void *memory);
#endif

// Generated delegate invocation helpers use abort for a null delegate. This
// platform compatibility header shadows the system stdlib.h in CX consumers,
// so keep the CRT declaration visible when generated C includes it.
#if defined(_MSC_VER)
#include <corecrt.h>
_ACRTIMP __declspec(noreturn) void __cdecl abort(void);
#elif defined(__GNUC__) || defined(__clang__)
_Noreturn void abort(void);
#else
void abort(void);
#endif

int cx_platform_random_bytes(void *buffer, size_t size);
int cx_platform_unix_time_100ns(uint64_t *time);
void cx_platform_uuid_lock(void);
void cx_platform_uuid_unlock(void);
int cx_platform_parse_float(const char *text, int single, double *result);
int cx_platform_format_float(char *buffer, size_t capacity, double value, int single);

#endif // __CX_STDLIB_PLATFORM_H__
