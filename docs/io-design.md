# Portable synchronous I/O design

This document defines the public `System.IO` surface and the portable behavior
shared by Windows and Linux. The API is synchronous. Platform calls live behind
the public CX declarations; native handles and OS-specific error values stay
private to the implementation.

## Design rules

- Keep the generated-code ABI at version 1. New public types and methods use the
  existing object, exception, array, and delegate representations.
- Use UTF-8 `System.String` paths and contents. Windows converts paths to
  UTF-16 at the Win32 boundary. Linux passes path bytes to POSIX unchanged;
  paths need not be valid UTF-8, although a path returned from the OS that is
  not valid UTF-8 raises `System.Text.EncodingException`.
- Path manipulation that does not query the OS is lexical. `GetFullPath` and
  current-directory access query the OS. Neither path normalization nor an
  `Exists` call is a security boundary; the operation that opens or mutates a
  path is authoritative and reports its own failure.
- Reject null arguments with `ArgumentNullException`, invalid ranges with
  `ArgumentOutOfRangeException`, malformed path values (including embedded
  NUL) with `ArgumentException`, and unsupported operations with
  `NotSupportedException`. `File.Exists` and `Directory.Exists` are explicit
  exceptions: they return false for null, malformed, missing, and inaccessible
  paths.
- `IOException` preserves operation, original path when known, native error
  domain (`win32` or `errno`), and native numeric code. Specialized exceptions
  are used where the native error has a stable corresponding type. Do not
  replace native details with a prior existence check.
- No finalizers are used. `Close`/`Dispose` are idempotent; explicit disposal
  owns handle release. A disposed stream throws `ObjectDisposedException` for
  operations requiring its handle.
- Blocking native calls execute through the runtime's GC-safe blocking
  boundary. A native call may not retain a pointer into a movable CX object
  across a safepoint; pin or copy buffers for the duration of the call.

## Public surface and signatures

The signatures below are the source-level contract. `uint` is used for array
offsets/counts because `Array<T>.Length` is `uint`; file sizes and positions use
signed `long` so invalid negative seek targets can be detected before crossing
the native boundary.

The current implementation provides the listed `Path` surface, the abstract
`Stream` contract, growable `MemoryStream`, OS-backed `FileStream` with
`FileMode`/`FileAccess`/`FileShare`, basic `File.Exists`, `File.Delete`,
`File.Copy`, `File.Move`, `File.ReadAllBytes`, and `File.WriteAllBytes`, and
`Directory.Exists`, `CreateDirectory`, non-recursive and recursive `Delete`, `Move`, and
current-directory get/set. `CreateDirectory` returns `DirectoryInfo`, and
`Directory.GetParent` and `DirectoryInfo` path, existence, create, delete, and
move operations are implemented. `File` also implements UTF-8 `ReadAllText`,
`WriteAllText`, `AppendAllText`, `ReadAllLines`, `WriteAllLines`, and
`AppendAllLines`, plus deferred `ReadLines`. `TextReader`, `TextWriter`,
`StringReader`, `StringWriter`, `StreamReader`, and `StreamWriter` now provide
buffered strict UTF-8 text operations with explicit ownership. Directory search
and enumeration and refreshable filesystem metadata are implemented. Access
and write timestamps and the portable read-only flag can be changed; other
attribute changes are unsupported. Stream fault-injection coverage exercises
short reads and writes, interrupted calls, partial disk-full failures,
flush/close errors, and failed construction. A blocking-call test forces
collection while file-stream reads and writes are parked and verifies the
transferred bytes afterward.

The following matrix records the .NET reference and the intentional CX limits:

| .NET reference | CX surface | CX behavior and limits |
|---|---|---|
| `System.IO.Path` | `Path` with lexical combine, rooted/full-qualified checks, component/extension helpers, full path, and temp path/file | Windows and Linux path grammars follow their native conventions; no symlink resolution. Linux invalid UTF-8 names and Windows unpaired UTF-16 results fail explicitly. |
| `System.IO.File` / `Directory` | Synchronous file operations, whole-file helpers, current directory, and eager/lazy search | UTF-8 is the built-in text encoding. `Exists` is a false-returning probe. Recursive traversal does not follow links. Cross-volume move is not emulated. |
| `System.IO.Stream` / `FileStream` / `MemoryStream` | 64-bit seekable stream contract with checked `uint` byte ranges and asynchronous copy | Stream instances are not safe for concurrent operations. Synchronous streams adapt async reads/writes through completed tasks; asynchronous transports override them. Linux `FileShare` cannot promise Windows-style deny sharing and unsupported guarantees are rejected. |
| `System.IO.TextReader` / `TextWriter` and stream/string variants | UTF-8 readers/writers and string-backed implementations | UTF-8 strict decode, optional input BOM consumption, no output BOM, and CR/LF/CRLF line endings. Other encodings wait for an encoding API. |
| `System.IO.FileSystemInfo` / `FileInfo` / `DirectoryInfo` | Refreshable metadata objects and file/directory operations | Metadata is not a snapshot; queries can race with outside changes. Only portable attributes and supported timestamps are surfaced. |

`System.IReader.Read(uint, ptr)` and `System.IWriter.Write(uint, const ptr)`
keep their existing pointer and partial-transfer contracts. The new `Stream`
API uses checked `byte[]` ranges and all-or-throw writes; it does not claim
those interfaces because a safe pointer adapter needs an explicit lifetime
and partial-transfer bridge. No adapter is currently exposed.

### Paths

`System.IO.Path` is a static class. It exposes `DirectorySeparatorChar`,
`AltDirectorySeparatorChar`, `PathSeparator`, and `VolumeSeparatorChar` as
read-only `char` properties and these methods:

| Signature | Contract |
|---|---|
| `static string Combine(string path1, string path2)`; `static string Combine(params string[] paths)` | Join non-empty segments; a rooted later segment replaces the accumulated path. |
| `static string Join(string path1, string path2)` | Lexically join without rooted-path replacement. |
| `static string GetFullPath(string path)`; `static string GetFullPath(string path, string basePath)` | Normalize against the process current directory, or the supplied fully-qualified base path. |
| `static bool IsPathRooted(string path)`; `static bool IsPathFullyQualified(string path)` | Platform path grammar; no filesystem access. |
| `static string GetFileName(string path)`; `static string GetFileNameWithoutExtension(string path)`; `static string GetDirectoryName(string path)` | Return the final component, final component without extension, or parent; return `null` when no component/parent exists. |
| `static string GetExtension(string path)`; `static string ChangeExtension(string path, string extension)` | Operate on the final component only; a leading dot alone is not an extension. |
| `static string GetTempPath()`; `static string GetTempFileName()` | Return the OS temporary directory, and atomically create a unique empty file there. |

On Windows, both slash forms are recognized as directory separators. A drive
prefix is rooted but is fully qualified only when followed by a root separator;
drive-relative paths such as `C:child` resolve against that drive's current
directory. UNC and device paths are handled by the Windows parser. On Linux,
only `/` is a separator and only a leading `/` is rooted and fully qualified.
The explicit `basePath` overload requires a fully-qualified base. `GetFullPath`
removes `.` and resolves `..` lexically without resolving symlinks or requiring
the final path to exist. `GetTempFileName` uses exclusive creation and retries
name collisions; it never returns a path that it did not create. Windows names
returned with unpaired UTF-16 surrogates fail with an encoding exception;
Linux names returned with invalid UTF-8 bytes fail the same way rather than
being silently replaced.

### Files and directories

`File` provides these methods (all path parameters are `string`): `bool
Exists(string path)`, `FileStream Create(string path)`, `FileStream Open(string
path, FileMode mode)`, `FileStream Open(string path, FileMode mode, FileAccess
access)`, `FileStream Open(string path, FileMode mode, FileAccess access,
FileShare share)`, `FileStream OpenRead(string path)`, `FileStream OpenWrite(string
path)`, `void Delete(string path)`, `void Copy(string source, string
destination)`, `void Copy(string source, string destination, bool overwrite)`,
`void Move(string source, string destination)`, `byte[] ReadAllBytes(string
path)`, `void WriteAllBytes(string path, byte[] bytes)`, `string ReadAllText(string
path)`, `void WriteAllText(string path, string contents)`, `void AppendAllText(string
path, string contents)`, `string[] ReadAllLines(string path)`, `void WriteAllLines(string
path, string[] lines)`, `void AppendAllLines(string path, string[] lines)`, and
lazy `IEnumerable<string> ReadLines(string path)`. UTF-8 is the only encoding
in this first surface; explicit encoding overloads wait for a supported
`System.Text.Encoding` contract.

Text reads reject malformed UTF-8 and consume one leading UTF-8 BOM. Text
writes use strict UTF-8 without a BOM and reject invalid CX Unicode scalar
values. Line reads recognize CR, LF, and CRLF;
line writes use `Environment.NewLine` and terminate each supplied line with a
newline. An empty file has no lines, and a final line terminator does not add an
extra empty line. `ReadLines` opens on the first `MoveNext`, uses independent
enumerator state, and closes the file on exhaustion, error, or early disposal.
Null contents, line arrays, or line elements are rejected.

`Open` defaults to exclusive sharing when only mode/access are supplied.
`OpenRead(path)` is read-only with read sharing. `OpenWrite(path)` uses
`OpenOrCreate`, write-only, exclusive sharing, positioned at the start without
truncating. `Create` creates or truncates and returns a `FileStream`. Invalid
`FileMode`, `FileAccess`, and `FileShare` values throw
`ArgumentOutOfRangeException`. Read-only access cannot be combined with
`CreateNew`, `Create`, or `Truncate`; `Append` requires write-only access. Those
incompatible mode/access pairs throw `ArgumentException` before native I/O.

On Linux, `FileShare.None` uses a nonblocking exclusive `flock`, while
read-only `FileShare.Read` uses a nonblocking shared `flock`. These advisory
locks coordinate CX callers that use this implementation; ordinary POSIX
opens can ignore them. Other Linux sharing combinations raise
`NotSupportedException`. Windows passes the requested share flags to
`CreateFileW` for kernel-enforced sharing checks.

Native file and directory failures map missing-file, missing-directory,
overlong-path, and access-denied cases to `FileNotFoundException`,
`DirectoryNotFoundException`, `PathTooLongException`, and
`UnauthorizedAccessException`. The I/O exception subclasses retain the
operation, path, native error domain, and native code through `IOException`.
Windows file opens also check path component length after failure because
`CreateFileW` may report `ERROR_PATH_NOT_FOUND` for a component beyond the
filesystem limit; the typed path-too-long exception keeps that original code.

`Directory` provides `bool Exists(string path)`, `DirectoryInfo
CreateDirectory(string path)`, `void Delete(string path)` (non-recursive), `void
Delete(string path, bool recursive)`, `void Move(string source, string
destination)`, `DirectoryInfo GetParent(string path)`, `string
GetCurrentDirectory()`, `void SetCurrentDirectory(string path)`, eager
`string[] GetFiles(string path)`, `GetDirectories`, and
`GetFileSystemEntries`, plus overloads taking `(string path, string
searchPattern)` and `(string path, string searchPattern, SearchOption option)`.
Lazy `IEnumerable<string> EnumerateFiles`, `EnumerateDirectories`, and
`EnumerateFileSystemEntries` have matching overloads. Search defaults to `"*"`
and `TopDirectoryOnly`. `SearchOption` has `TopDirectoryOnly` and
`AllDirectories`. Wildcards `*` and `?` match within one name component;
bracket expressions are literal. Matching is ASCII case-insensitive on Windows
and case-sensitive on Linux. Recursive enumeration does not follow
directory symlinks/reparse points and reports enumeration errors instead of
silently returning a partial result.

`File.Exists` and `Directory.Exists` return `false` for null, malformed, missing,
or inaccessible paths. Mutating/opening operations report the actual error.
Deleting a missing file succeeds as a no-op; deleting a missing directory is an
error. Directory creation is idempotent and creates missing parent
directories. Non-recursive deletion of a nonempty
directory fails. Recursive deletion removes symlinks and reparse points as
entries without traversing their targets. `Copy` does not overwrite unless its
explicit overwrite argument is true. `Move` is same-volume atomic where the OS provides that
guarantee; cross-volume behavior is an error rather than a copy/delete fallback.
Copying a symbolic link copies the link itself when the platform supports it;
deleting a link removes that link and never traverses its target.

### Streams and text

`Stream` is an abstract `IDisposable` base exposing `bool CanRead`, `bool
CanWrite`, `bool CanSeek`, `long Length`, `long Position`, `void Flush()`, `int
Read(byte[] buffer, uint offset, uint count)`, `Task<uint> ReadAsync(byte[]
buffer, uint offset, uint count, CancellationToken cancellationToken)`, `int
ReadByte()`, `void ReadExactly(byte[] buffer, uint offset, uint count)`, `void
Write(byte[] buffer, uint offset, uint count)`, `Task WriteAsync(byte[] buffer,
uint offset, uint count, CancellationToken cancellationToken)`, `void WriteByte(byte
value)`, `long Seek(long offset, SeekOrigin origin)`, `void SetLength(long
value)`, `void CopyTo(Stream destination)`, `Task CopyToAsync(Stream
destination)`, `Task CopyToAsync(Stream destination, CancellationToken
cancellationToken)`, `void Close()`, and `void Dispose()`.
Read may return fewer than `count` bytes, including zero only at end of stream,
and must never return more than requested;
`ReadExactly` throws `EndOfStreamException` if the source returns zero before
the requested range is filled, and rejects negative or over-reported counts.
Synchronous `CopyTo` rejects negative or over-reported read counts before
passing the count to the destination. Writes either complete the requested
range or throw. Stream methods
validate the entire array range before I/O. Async read/write methods also have
no-token overloads that use `CancellationToken.None`; their base implementations
adapt synchronous streams, while asynchronous transports can override them.
The base adapters validate buffer ranges synchronously, then capture
cancellation and I/O failures in canceled or faulted tasks; successful
synchronous transfers return completed tasks.
`CopyToAsync` validates that the source is readable and the destination is
writable, then copies through an 81,920-byte buffer using read/write task
continuations. Cancellation and faults propagate through its returned task.
If cancellation is requested before the final read continuation handles EOF,
the copy completes as canceled instead of reporting success.
Async transports can keep the caller thread free while transfers are pending;
synchronous streams complete each adapted transfer inline.

`FileStream` is constructed from a path, `FileMode`, `FileAccess`, and optional
`FileShare`; it owns its OS handle. `MemoryStream` owns a growable byte buffer
and supports the same read/write/seek surface. Its maximum capacity is limited
to the representable `uint` array size; writes grow with checked arithmetic and
zero-fill gaps. Construction from a byte array copies it; `ToArray` returns a
copy. `GetBuffer` is not exposed until array mutability and ownership contracts
are specified. `FileMode` values are
`CreateNew`, `Create`, `Open`, `OpenOrCreate`, `Truncate`, and `Append`;
`FileAccess` values are `Read`, `Write`, and `ReadWrite`; `FileShare` is a flags
enum with `None`, `Read`, `Write`, `Delete`, `ReadWrite`, `ReadDelete`,
`WriteDelete`, and `ReadWriteDelete`; `SeekOrigin` values are `Begin`,
`Current`, and `End`.

`TextReader` and `TextWriter` define scalar-character, character-array, string,
and line operations. `Read(char[] buffer, uint index, uint count)` returns the
number of Unicode scalar values copied, may return fewer than `count`, and
returns zero at end of input. Its `int` result bounds one call to `int.MaxValue`;
`Write(char[] buffer, uint index, uint count)` and its `WriteLine` form validate
the whole range before writing. Both provide `Close` and deterministic
`Dispose`; writers expose
`NewLine` (default `Environment.NewLine`) and `Flush`. `StreamReader` and
`StreamWriter` wrap a readable or writable stream and accept `leaveOpen`,
defaulting to false. Their current encoding is strict UTF-8; writers emit no
BOM, and readers consume one initial UTF-8 BOM. `StringReader` and
`StringWriter` operate on in-memory text. Line reading recognizes CRLF as one
terminator and lone CR or LF as terminators; terminators are excluded from
returned lines. `ReadLine` returns null only when EOF occurs before any
character of a new line. Stream wrappers buffer bytes in 4096-byte chunks and
retain UTF-8 decoder state across buffer boundaries.

### Metadata and errors

`FileSystemInfo` supplies normalized `FullName` and `Name`, `Exists`, read-only
`Attributes`, UTC creation/access/write timestamps, `Refresh`, and `Delete`.
`FileInfo` and `DirectoryInfo` add type-specific operations (`Length`, `Open`,
`Create`, `MoveTo`, `CopyTo`, `GetFiles`, `GetDirectories`, and
`GetFileSystemEntries`); `DirectoryInfo` also exposes lazy file, directory, and
file-system-entry enumeration. These methods delegate to the matching static
`File` or `Directory` implementation. `FileAttributes`
represents portable values (`ReadOnly`, `Hidden`, `Directory`, `Archive`, and
`ReparsePoint`); unsupported platform bits are not synthesized. Metadata is
loaded on first property access and remains cached until `Refresh` or a move
changes the object's path. Existence probes return false for missing or wrong-
kind paths; attributes, timestamps, and file length throw when the object does
not exist. Linux reports inode change time as `CreationTimeUtc` because common
filesystems do not expose a portable creation timestamp. Access and write UTC
timestamps can be changed; creation timestamps and file attributes are
otherwise read-only. `IsReadOnly` and `SetReadOnly(bool)` expose the portable
read-only-bit mutation; changing other flags is not supported, and Linux
symbolic-link read-only mutation is rejected. Accessing missing file metadata
throws `FileNotFoundException` with both `FileName` and `IOException.Path` set
to the normalized path; missing directory metadata throws
`DirectoryNotFoundException` with `IOException.Path` set. These cache-derived
exceptions have no native error domain or code because the metadata refresh
probe records absence rather than returning an OS failure.

The existing `System.IO.IOException` hierarchy is reused. This table defines
the exception contract shared by the public methods; operation and path fields
are populated for native failures whenever the failing path is known.

| Condition | Public result | Scope and notes |
| --- | --- | --- |
| Null required path, buffer, destination, or line collection | `ArgumentNullException` | `File.Exists` and `Directory.Exists` instead return `false` for null paths. |
| Invalid byte/character buffer range, negative capacity/length, or invalid enum value | `ArgumentOutOfRangeException` | Checked before native I/O. |
| Embedded NUL in a path; incompatible mode/access combination | `ArgumentException` | Incompatible mode/access is rejected before opening. |
| Missing file leaf during open or file metadata access | `FileNotFoundException` | Metadata access also sets `FileName`; native failures retain `IOException` details. |
| Missing parent directory, missing directory operation target, or missing directory metadata | `DirectoryNotFoundException` | Reports the normalized failing path. |
| Permission or ACL denial | `UnauthorizedAccessException` | Preserves native error domain and code. |
| Overlong path component | `PathTooLongException` | Preserves the native code, including Windows path-not-found codes used for overlong components. |
| `ReadExactly` reaches EOF before filling the requested range | `EndOfStreamException` | Position reflects bytes already read. |
| A stream returns a negative or over-reported byte count, or returns no async task | `InvalidOperationException` | `ReadExactly`, synchronous/asynchronous copy, and content materialization reject a broken stream contract. |
| Stream operation after close/disposal | `ObjectDisposedException` | `Close` and `Dispose` themselves remain idempotent. |
| Unsupported platform sharing or operation | `NotSupportedException` | For example, unsupported Linux `FileShare` combinations or copying from a stream that reports `CanRead == false`. |
| Existing destination without overwrite, sharing collision, nonempty nonrecursive directory deletion, or other generic native I/O failure | `IOException` | Native operation, failing path, domain, and code are retained when available. |
| Invalid UTF-8 input or an OS-returned path that cannot be represented as CX text | `System.Text.EncodingException` | No replacement characters are silently introduced. |

No API silently suppresses an I/O failure except the documented `Exists`
probes and best-effort deletion of an absent file/directory. The file-I/O CX
consumer exercises typed catches for missing-file and missing-directory
metadata and open failures; native C tests cover typed path, permission,
sharing, collision, and end-of-stream failures across the supported platform
and linkage matrix.

## Ownership and implementation boundaries

Public CX declarations mirror their native implementation paths under
`platform/common`, `platform/win`, or `platform/linux`. Private native handles
are opaque CX fields and are never exposed as public pointers. Common code owns
validation, array-range checking, text policy, and stable exception selection;
platform code owns native open/read/write/seek/stat/directory calls and captures
the error code immediately. Handle creation uses race-safe native flags rather
than an `Exists`-then-open sequence. Windows file opens use UTF-16 APIs and
explicit sharing flags. Linux uses descriptor APIs with close-on-exec and
preserves `errno` before cleanup or allocation can overwrite it.

The first implementation does not adapt `Stream` to pointer-based `IReader` or
`IWriter`; those contracts remain unchanged. Any later adapter must document
buffer lifetime and partial-transfer behavior, and must retain the byte-count
result of `IWriter.Write`. Concurrent operations on one stream are unsupported;
closing and an in-flight operation are serialized so a recycled native handle
cannot be used. Directory iterators own their handles and must be disposed on
early exit, fault, or completion. Because the runtime has no finalizers,
deterministic disposal (with `try`/`finally` until CX `using` syntax is
available) is required.

Streaming APIs use bounded buffers and do not allocate the entire file. Whole
file convenience methods may allocate the returned array/string, but use
checked size growth and reject data exceeding CX's `uint` array/string limit.
Enumeration is lazy for iterator APIs and owns its native enumeration handle
until exhaustion or explicit disposal; eager APIs consume and dispose that
iterator. Recursive traversal is depth-first and does not recurse through
symbolic links or reparse points. Directory symlinks are returned by directory
searches when their targets are directories. If an iterator is abandoned,
explicit disposal is the supported cleanup mechanism.

## Delivery sequence

1. This contract and an API/source mapping review.
2. Path primitives, native error translation, file and directory operations,
   metadata, and exclusive temporary-file creation.
3. Stream abstractions and native file/memory stream implementations.
4. UTF-8 readers, writers, and file text helpers.
5. Lazy/eager enumeration and filesystem-info objects.
6. Examples, usage documentation, and performance review.

The first implementation slice will cover path classification, joining,
component extraction, extension changes, and normalized full paths. OS-backed
temporary path/file behavior follows with the platform filesystem primitives.
