#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cxcore.h"
#include "cxruntime.h"
#undef assert
#define assert(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "assertion failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef struct cxcore_System_String cx_string;
extern void cxcore_System_String___constructor__2(
    cx_string *value, cx_uint length, cx_ptr data);

static cx_string *make_string(const char *value) {
    cx_uint length = (cx_uint)strlen(value);
    cx_byte *bytes = length == 0 ? CX_NULL : cxcore_System_Memory_Alloc(length);
    cx_string *result = cxcore_System_Memory_Alloc((cx_uint)sizeof(*result));
    if (length != 0) memcpy(bytes, value, length);
    cxcore_System_String___constructor__2(result, length, bytes);
    return result;
}

static void assert_string(const cx_string *value, const char *expected) {
    size_t expectedLength = strlen(expected);
    assert(value != CX_NULL);
    if (value->_length != expectedLength ||
        (expectedLength != 0 && memcmp(value->_data, expected, expectedLength) != 0)) {
        fprintf(stderr, "expected [%s] (%zu bytes), got [%.*s] (%u bytes)\n",
            expected, expectedLength, (int)value->_length,
            (const char *)value->_data, value->_length);
    }
    assert(value->_length == expectedLength);
    if (expectedLength != 0)
        assert(memcmp(value->_data, expected, expectedLength) == 0);
}

int main(void) {
    cx_bool relativeIsRooted = CX_FALSE;
#if defined(_WIN32)
    const char *separator = "\\";
    const char *relativeRoot = "C:child";
    const char *absoluteRoot = "C:\\child";
    relativeIsRooted = CX_TRUE;
#else
    const char *separator = "/";
    const char *relativeRoot = "child";
    const char *absoluteRoot = "/child";
#endif
    char combined[32];
    cx_string *path1 = make_string("alpha");
    cx_string *path2 = make_string("beta");
    cx_string *value;
    struct cxcore_System_Nullable optionalPath;

    (void)snprintf(combined, sizeof(combined), "alpha%sbeta", separator);
    value = cxcore_System_IO_Path_Combine(path1, path2);
    assert_string(value, combined);
    value = cxcore_System_IO_Path_Join(path1, make_string(absoluteRoot));
#if defined(_WIN32)
    assert_string(value, "alpha\\C:\\child");
#else
    (void)snprintf(combined, sizeof(combined), "alpha%schild", separator);
    assert_string(value, combined);
#endif

    assert(cxcore_System_IO_Path_IsPathRooted(make_string(relativeRoot)) ==
        relativeIsRooted);
    assert(cxcore_System_IO_Path_IsPathFullyQualified(make_string(absoluteRoot)));
    assert(!cxcore_System_IO_Path_IsPathFullyQualified(make_string(relativeRoot)));

    value = cxcore_System_IO_Path_GetFileName(make_string("dir.name/file.txt"));
    assert_string(value, "file.txt");
    value = cxcore_System_IO_Path_GetFileName(make_string("dir.name/file.txt/"));
    assert_string(value, "");
    value = cxcore_System_IO_Path_GetFileNameWithoutExtension(
        make_string("dir.name/file.txt"));
    assert_string(value, "file");
    value = cxcore_System_IO_Path_GetFileNameWithoutExtension(
        make_string("dir/.hidden"));
    assert_string(value, ".hidden");
    value = cxcore_System_IO_Path_GetExtension(make_string("dir.name/file.txt"));
    assert_string(value, ".txt");
    optionalPath = cxcore_System_IO_Path_GetDirectoryName(make_string("dir/sub/file"));
    assert(optionalPath._hasValue && optionalPath._obj != CX_NULL);
    value = (cx_string *)optionalPath._obj;
    assert_string(value, "dir/sub");
    optionalPath = cxcore_System_IO_Path_GetDirectoryName(make_string("/file"));
    assert(optionalPath._hasValue && optionalPath._obj != CX_NULL);
    value = (cx_string *)optionalPath._obj;
    assert_string(value, "/");
    optionalPath = cxcore_System_IO_Path_GetDirectoryName(make_string("file"));
    assert(!optionalPath._hasValue && optionalPath._obj == CX_NULL);
    value = cxcore_System_IO_Path_ChangeExtension(
        make_string("dir/file.old"), make_string("new"));
    assert_string(value, "dir/file.new");
    value = cxcore_System_IO_Path_ChangeExtension(
        make_string("file.old"), make_string(""));
    assert_string(value, "file.");

    value = cxcore_System_IO_Path_GetFullPath(make_string("alpha/../beta"));
    assert(cxcore_System_IO_Path_IsPathFullyQualified(value));
    assert_string(cxcore_System_IO_Path_GetFileName(value), "beta");
#if defined(_WIN32)
    value = cxcore_System_IO_Path_GetFullPath__2(
        make_string("child"), make_string("C:\\base\\folder"));
    assert(cxcore_System_IO_Path_IsPathFullyQualified(value));
    assert_string(cxcore_System_IO_Path_GetFileName(value), "child");
#else
    value = cxcore_System_IO_Path_GetFullPath__2(
        make_string("child"), make_string("/base/folder"));
    assert(cxcore_System_IO_Path_IsPathFullyQualified(value));
    assert_string(value, "/base/folder/child");
#endif

    value = cxcore_System_IO_Path_GetTempPath();
    assert(cxcore_System_IO_Path_IsPathFullyQualified(value));
    assert(value->_length != 0);
    value = cxcore_System_IO_Path_GetTempFileName();
    assert(cxcore_System_IO_Path_IsPathFullyQualified(value));
#if defined(_WIN32)
    {
        struct cxcore_System_WideString *wide =
            cxcore_System_String_ToWideString(value);
        wchar_t *nativePath = (wchar_t *)malloc(
            ((size_t)wide->_length + 1u) * sizeof(wchar_t));
        assert(nativePath != NULL);
        memcpy(nativePath, wide->_data, (size_t)wide->_length * sizeof(wchar_t));
        nativePath[wide->_length] = L'\0';
        assert(DeleteFileW(nativePath));
        free(nativePath);
    }
#else
    {
        char *nativePath = (char *)malloc((size_t)value->_length + 1u);
        assert(nativePath != NULL);
        memcpy(nativePath, value->_data, value->_length);
        nativePath[value->_length] = '\0';
        assert(unlink(nativePath) == 0);
        free(nativePath);
    }
#endif

    return 0;
}
