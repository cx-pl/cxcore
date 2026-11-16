#include <assert.h>
#include "cxcore.h"
#include "cxruntime.h"

int main(void) {
    struct cxcore_System_IO_MemoryStream *stream = cxcore_System_Memory_Alloc(
        cxcore_System_IO_MemoryStream___typeinfo.Size);
    struct cxcore_System_Collections_Array *source;
    struct cxcore_System_Collections_Array *destination;
    cx_byte *sourceBytes;
    cx_byte *destinationBytes;

    assert(stream != CX_NULL);
    cxcore_System_IO_MemoryStream___constructor(stream);
    source = cx_array_new(3u, (cx_uint)sizeof(cx_byte));
    sourceBytes = (cx_byte *)source->_data;
    sourceBytes[0] = 17u;
    sourceBytes[1] = 34u;
    sourceBytes[2] = 51u;

    cxcore_System_IO_MemoryStream_Write(stream, source, 0u, 3u);
    assert(cxcore_System_IO_MemoryStream_Length___get(stream) == 3);
    assert(cxcore_System_IO_MemoryStream_Position___get(stream) == 3);
    assert(cxcore_System_IO_MemoryStream_Seek(
        stream, 5, cxcore_System_IO_SeekOrigin_Begin) == 5);
    cxcore_System_IO_MemoryStream_WriteByte(stream, 99u);
    assert(cxcore_System_IO_MemoryStream_Length___get(stream) == 6);

    destination = cxcore_System_IO_MemoryStream_ToArray(stream);
    destinationBytes = (cx_byte *)destination->_data;
    assert(destination->_length == 6u);
    assert(destinationBytes[0] == 17u);
    assert(destinationBytes[1] == 34u);
    assert(destinationBytes[2] == 51u);
    assert(destinationBytes[3] == 0u);
    assert(destinationBytes[4] == 0u);
    assert(destinationBytes[5] == 99u);

    cxcore_System_IO_MemoryStream_SetLength(stream, 2);
    assert(cxcore_System_IO_MemoryStream_Position___get(stream) == 2);
    cxcore_System_IO_MemoryStream_SetLength(stream, 5);
    cxcore_System_IO_MemoryStream_Position___set(stream, 20);
    cxcore_System_IO_MemoryStream_Write(stream, source, 0u, 0u);
    assert(cxcore_System_IO_MemoryStream_Length___get(stream) == 5);

    cxcore_System_IO_MemoryStream_Position___set(stream, 0);
    destination = cx_array_new(5u, (cx_uint)sizeof(cx_byte));
    assert(cxcore_System_IO_MemoryStream_Read(stream, destination, 0u, 5u) == 5);
    destinationBytes = (cx_byte *)destination->_data;
    assert(destinationBytes[0] == 17u);
    assert(destinationBytes[1] == 34u);
    assert(destinationBytes[2] == 0u);
    assert(destinationBytes[3] == 0u);
    assert(destinationBytes[4] == 0u);
    assert(cxcore_System_IO_MemoryStream_ReadByte(stream) == -1);

    cxcore_System_IO_MemoryStream_Dispose(stream);
    cxcore_System_IO_MemoryStream_Dispose(stream);
    assert(cxcore_System_IO_MemoryStream_CanRead___get(stream) == CX_FALSE);
    return 0;
}
