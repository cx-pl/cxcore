param([string] $CompilerDll = (Join-Path $PSScriptRoot '../../cxc/src/CxCompiler/bin/Debug/net10.0/CxCompiler.dll'))
$ErrorActionPreference = 'Stop'
$runtimeRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$workspaceRoot = (Resolve-Path (Join-Path $runtimeRoot '..')).Path
$scratch = Join-Path $workspaceRoot ".build/io-metadata-$([guid]::NewGuid().ToString('N'))"
$sources = Join-Path $scratch 'sources'
$output = Join-Path $scratch 'generated'
$coreOutput = Join-Path $runtimeRoot 'src/.obj'
New-Item -ItemType Directory -Path $sources -Force | Out-Null

# Refresh the generated declarations used to build the native fallback overlay.
& dotnet $CompilerDll --emit-only -o $coreOutput (Join-Path $runtimeRoot 'src/cxcore.cxproj')
if ($LASTEXITCODE -ne 0) { throw 'Core header generation failed.' }

# Keep this list limited to new I/O API types. The existing IOException
# hierarchy is already part of the checked-in core metadata.
$apiTypes = @('Path', 'File', 'Directory', 'FileSystemInfo',
    'DirectoryInfo', 'FileInfo', 'FileAttributes',
    'Stream', 'TextReader', 'TextWriter', 'StringReader', 'StringWriter',
    'StreamReader', 'StreamWriter', 'SearchOption', 'DirectoryEnumerator',
    'DirectoryEntriesEnumerable', 'DirectoryEntriesEnumerator')
foreach ($name in $apiTypes) {
    Copy-Item -LiteralPath (Join-Path $runtimeRoot "src/System/IO/$name.cx") -Destination $sources
}
# This metadata-only project uses declaration stubs for text wrappers. The real
# implementation and IDisposable maps are emitted by the full core project.
$textMetadataSources = @{
    'TextReader' = @'
namespace System.IO;
public abstract class TextReader {
    private bool _hasPendingCharacter;
    private int _pendingCharacter;
    public abstract int Read();
    public abstract void Dispose();
    public virtual extern string ReadLine();
    public virtual extern string ReadToEnd();
    public virtual extern void Close();
}
'@
    'TextWriter' = @'
namespace System.IO;
public abstract class TextWriter {
    private string _newLine;
    public string NewLine { extern const get; extern set; }
    public extern constructor();
    public abstract void Write(char value);
    public abstract void Dispose();
    public virtual extern void Flush();
    public virtual extern void Write(string value);
    public virtual extern void WriteLine();
    public virtual extern void WriteLine(string value);
    public virtual extern void Close();
}
'@
    'Stream' = @'
namespace System.IO;
public abstract class Stream {
    public virtual bool CanRead { get { return false; } }
    public virtual bool CanWrite { get { return false; } }
    public virtual bool CanSeek { get { return false; } }
    public virtual long Length { get { return 0; } }
    public virtual long Position { get { return 0; } set {} }
    public abstract void Flush();
    public abstract int Read(byte[] buffer, uint offset, uint count);
    public abstract void Write(byte[] buffer, uint offset, uint count);
    public abstract long Seek(long offset, SeekOrigin origin);
    public abstract void SetLength(long value);
    public abstract void Dispose();
}
'@
    'StringReader' = @'
namespace System.IO;
public final class StringReader : TextReader {
    private string _text;
    private uint _position;
    private bool _disposed;
    public extern constructor(string text);
    public override extern int Read();
    public override extern string ReadToEnd();
    public override extern void Dispose();
}
'@
    'StringWriter' = @'
namespace System.IO;
public final class StringWriter : TextWriter {
    private System.StringBuilder _builder;
    private bool _disposed;
    public extern constructor();
    public extern constructor(uint capacity);
    public override extern void Write(char value);
    public override extern void Write(string value);
    public extern string ToString();
    public override extern void Flush();
    public override extern void Dispose();
}
'@
    'StreamReader' = @'
namespace System.IO;
public class StreamReader : TextReader {
    private Stream _stream;
    private bool _leaveOpen;
    private byte[] _buffer;
    private uint _bufferOffset;
    private uint _bufferCount;
    private uint _bytePosition;
    private bool _initialized;
    private bool _hasPrefetched;
    private int _prefetched;
    private bool _disposed;
    public extern constructor(Stream stream);
    public extern constructor(Stream stream, bool leaveOpen);
    public Stream BaseStream { extern const get; }
    public override extern int Read();
    public override extern void Dispose();
}
'@
    'StreamWriter' = @'
namespace System.IO;
public class StreamWriter : TextWriter {
    private Stream _stream;
    private bool _leaveOpen;
    private byte[] _buffer;
    private uint _bufferCount;
    private bool _disposed;
    public extern constructor(Stream stream);
    public extern constructor(Stream stream, bool leaveOpen);
    public Stream BaseStream { extern const get; }
    public override extern void Write(char value);
    public override extern void Flush();
    public override extern void Dispose();
}
'@
}
foreach ($name in $textMetadataSources.Keys) {
    [IO.File]::WriteAllText((Join-Path $sources "$name.cx"),
        $textMetadataSources[$name], [Text.UTF8Encoding]::new($false))
}
$directoryMetadataSources = @{
    'DirectoryEnumerator' = @'
namespace System.IO;
internal class DirectoryEnumerator {
    private ptr _handle;
    private string _path;
    private string _currentName;
    private bool _currentIsDirectory;
    private bool _currentIsLink;
    private bool _finished;
    private bool _disposed;
    public constructor(string path) {}
    private static extern ptr OpenNative(string path);
    private static extern bool MoveNextNative(ptr handle, string path, DirectoryEnumerator owner);
    private static extern void CloseNative(ptr handle, string path);
    public string PathValue { const get; }
    public string CurrentName { const get; }
    public bool CurrentIsDirectory { const get; }
    public bool CurrentIsLink { const get; }
    public bool MoveNext() { return false; }
    public void Dispose() {}
}
'@
    'DirectoryEntriesEnumerable' = @'
namespace System.IO;
internal final class DirectoryEntriesEnumerable {
    private string _path;
    private string _pattern;
    private int _kind;
    private bool _recursive;
    public constructor(string path, string pattern, int kind, bool recursive) {}
    public extern System.Collections.IEnumerator<string> GetEnumerator() const;
}
'@
    'DirectoryEntriesEnumerator' = @'
namespace System.IO;
internal final class DirectoryEntriesEnumerator {
    private System.Collections.Stack<System.IO.DirectoryEnumerator> _directories;
    private string _rootPath;
    private string _pattern;
    private int _kind;
    private bool _recursive;
    private bool _started;
    private bool _finished;
    private bool _disposed;
    private string _current;
    public constructor(string path, string pattern, int kind, bool recursive) {}
    private static extern bool IsCaseSensitiveNative();
    public string Current { const get; }
    public bool MoveNext() { return false; }
    public void Dispose() {}
}
'@
}
foreach ($name in $directoryMetadataSources.Keys) {
    [IO.File]::WriteAllText((Join-Path $sources "$name.cx"),
        $directoryMetadataSources[$name], [Text.UTF8Encoding]::new($false))
}
[IO.File]::WriteAllText((Join-Path $sources 'FileSystemInfo.cx'), @'
namespace System.IO;
public abstract class FileSystemInfo {
    protected string _fullName;
    private bool _directoryKind;
    private bool _initialized;
    protected bool _exists;
    private bool _isReadOnly;
    private FileAttributes _attributes;
    protected long _length;
    private System.DateTime _creationTimeUtc;
    private System.DateTime _lastAccessTimeUtc;
    private System.DateTime _lastWriteTimeUtc;
    protected extern constructor(string path, bool directoryKind);
    private static extern void RefreshNative(string path, FileSystemInfo owner);
    private static extern void SetTimestampNative(string path, bool directoryKind, int timeKind, long milliseconds);
    private static extern void SetReadOnlyNative(string path, bool directoryKind, bool readOnly);
    protected extern void EnsureInitialized();
    protected extern void SetFullName(string path);
    public string FullName { extern const get; }
    public string Name { extern const get; }
    public bool Exists { extern const get; }
    public FileAttributes Attributes { extern const get; }
    public bool IsReadOnly { extern const get; }
    public System.DateTime CreationTimeUtc { extern const get; }
    public System.DateTime LastAccessTimeUtc { extern const get; extern set; }
    public System.DateTime LastWriteTimeUtc { extern const get; extern set; }
    public extern void Refresh();
    public extern void SetReadOnly(bool value);
    public abstract void Delete();
}
'@, [Text.UTF8Encoding]::new($false))
[IO.File]::WriteAllText((Join-Path $sources 'Directory.cx'), @'
namespace System.IO;
public static class Directory {
    public static extern bool Exists(string path);
    public static extern DirectoryInfo CreateDirectory(string path);
    public static extern void Delete(string path);
    public static extern void Delete(string path, bool recursive);
    public static extern void Move(string source, string destination);
    public static extern string GetCurrentDirectory();
    public static extern void SetCurrentDirectory(string path);
    public static extern DirectoryInfo GetParent(string path);
    public static extern string[] GetFiles(string path);
    public static extern string[] GetFiles(string path, string pattern);
    public static extern string[] GetFiles(string path, string pattern, SearchOption option);
    public static extern string[] GetDirectories(string path);
    public static extern string[] GetDirectories(string path, string pattern);
    public static extern string[] GetDirectories(string path, string pattern, SearchOption option);
    public static extern string[] GetFileSystemEntries(string path);
    public static extern string[] GetFileSystemEntries(string path, string pattern);
    public static extern string[] GetFileSystemEntries(string path, string pattern, SearchOption option);
    public static extern System.Collections.IEnumerable<string> EnumerateFiles(string path);
    public static extern System.Collections.IEnumerable<string> EnumerateFiles(string path, string pattern);
    public static extern System.Collections.IEnumerable<string> EnumerateFiles(string path, string pattern, SearchOption option);
    public static extern System.Collections.IEnumerable<string> EnumerateDirectories(string path);
    public static extern System.Collections.IEnumerable<string> EnumerateDirectories(string path, string pattern);
    public static extern System.Collections.IEnumerable<string> EnumerateDirectories(string path, string pattern, SearchOption option);
    public static extern System.Collections.IEnumerable<string> EnumerateFileSystemEntries(string path);
    public static extern System.Collections.IEnumerable<string> EnumerateFileSystemEntries(string path, string pattern);
    public static extern System.Collections.IEnumerable<string> EnumerateFileSystemEntries(string path, string pattern, SearchOption option);
}
'@, [Text.UTF8Encoding]::new($false))
# The legacy fallback metadata fragment cannot model the new Stream dependency
# graph. Keep its File type metadata limited to its native path operations;
# the full generated-core metadata contains the complete FileStream surface.
$fileMetadataSource = [IO.File]::ReadAllText((Join-Path $sources 'File.cx'))
$fileMetadataSource = [regex]::Replace($fileMetadataSource,
    '(?s)\r?\n\s*public static FileStream Create\(string path\).*?(?=\r?\n\})', '')
[IO.File]::WriteAllText((Join-Path $sources 'File.cx'),
    $fileMetadataSource, [Text.UTF8Encoding]::new($false))
# Keep the fallback metadata scratch project independent of the Stream graph.
# Generated-core metadata contains the complete FileInfo implementation.
$fileInfoMetadataSource = [IO.File]::ReadAllText((Join-Path $sources 'FileInfo.cx'))
$fileInfoMetadataSource = [regex]::Replace($fileInfoMetadataSource,
    '(?ms)^    public long Length\s*\{\r?\n.*?^    \}',
    "`n    public long Length { extern const get; }")
foreach ($method in @('OpenRead', 'OpenWrite', 'Create')) {
    $fileInfoMetadataSource = [regex]::Replace($fileInfoMetadataSource,
        "(?ms)^    public FileStream $method\(\)\s*\{\r?\n.*?^    \}", '')
}
[IO.File]::WriteAllText((Join-Path $sources 'FileInfo.cx'),
    $fileInfoMetadataSource, [Text.UTF8Encoding]::new($false))
[IO.File]::WriteAllText((Join-Path $sources 'api.cxproj'),
    "name: cxcore`ntype: Library`n", [Text.UTF8Encoding]::new($false))
& dotnet $CompilerDll --emit-only -o $output (Join-Path $sources 'api.cxproj')
if ($LASTEXITCODE -ne 0) { throw 'I/O metadata generation failed.' }

$metadata = [IO.File]::ReadAllText((Join-Path $output 'cxcore.c'))
. (Join-Path $PSScriptRoot 'ConvertTo-CoreMetadataFragment.ps1')
$metadata = ConvertTo-CoreMetadataFragment $metadata
$metadata = $metadata.Replace('#include "cxcore.internal.h"', '#include "cxcore.h"')
$metadata = $metadata.Replace('CX_CXCORE_API', 'CX_API')
$metadata = $metadata.Replace('#if !defined(CX_STATIC_LINK)', '#if defined(CX_DYNAMIC_MODULE)')
$metadata = $metadata.Replace('__cx_module_init_CXCORE', '__cx_io_init_CXCORE')
$metadata = $metadata.Replace('__cx_module_once_CXCORE', '__cx_io_module_once_CXCORE')
$metadata = $metadata.Replace('__namespace', '__io_namespace')
$metadata = [regex]::Replace($metadata,
    '(?m)^extern struct cxcore_System_Reflection_TypeInfo cxcore_System_IO_Path___typeinfo;\r?\n', '')
[IO.File]::WriteAllText((Join-Path $runtimeRoot 'src/cxio.metadata.c'),
    $metadata, [Text.UTF8Encoding]::new($false))

# The checked-in fallback header predates some exception CX declarations. Keep
# its overlay narrow: add only exception layouts/prototypes absent from the
# checked-in header set, plus the new static Path type and its API.
$generatedHeader = [IO.File]::ReadAllText((Join-Path $coreOutput 'cxcore.internal.h'))
$fallbackHeaderPaths = @(
    (Join-Path $runtimeRoot 'src/cxcore.h'),
    (Join-Path $runtimeRoot 'src/cxthreading.h'),
    (Join-Path $runtimeRoot 'src/cxtext.api.h'),
    (Join-Path $runtimeRoot 'src/cxstringbuilder.api.h'),
    (Join-Path $runtimeRoot 'src/cxparse.api.h'))
$fallbackHeaders = ($fallbackHeaderPaths | ForEach-Object { [IO.File]::ReadAllText($_) }) -join "`n"
$exceptionTypes = [regex]::Matches($generatedHeader,
    '(?m)^CX_TYPE_DEF\((cxcore_System_[A-Za-z0-9_]*Exception)\)\s*\{[\s\S]*?^\};')
$overlay = [Text.StringBuilder]::new()
[void]$overlay.AppendLine('// Generated compatibility declarations for native fallback builds.')
$fileAttributesEnum = [regex]::Match($generatedHeader,
    '(?m)^typedef enum (cxcore_System_IO_FileAttributes)\s*\{[\s\S]*?^\}\s*\1;')
if (-not $fileAttributesEnum.Success) { throw 'FileAttributes enum was not generated.' }
[void]$overlay.AppendLine($fileAttributesEnum.Value)
[void]$overlay.AppendLine('CX_TYPEINFO_DECL(cxcore_System_IO_FileAttributes);')
foreach ($name in $apiTypes) {
    if ($name -eq 'DirectoryInfo' -or $name -eq 'FileInfo' -or
        $name -eq 'FileSystemInfo' -or
        $name -eq 'DirectoryEnumerator' -or
        $name -eq 'Stream' -or
        $name -eq 'TextReader' -or $name -eq 'TextWriter' -or
        $name -eq 'StringReader' -or $name -eq 'StringWriter') {
        $typeDefinition = [regex]::Match($generatedHeader,
            "(?m)^CX_TYPE_DEF\(cxcore_System_IO_$name\)\s*\{[\s\S]*?^\};")
        if (-not $typeDefinition.Success) { throw "$name type layout was not generated." }
        [void]$overlay.AppendLine($typeDefinition.Value)
    } else {
        [void]$overlay.AppendLine("CX_STATIC_TYPE_DEF(cxcore_System_IO_$name);")
    }
}
[void]$overlay.AppendLine('struct cxcore_System_IO_DirectoryEntriesEnumerable;')
[void]$overlay.AppendLine('struct cxcore_System_IO_DirectoryEntriesEnumerator;')
[void]$overlay.AppendLine('struct cxcore_System_IO_FileStream;')
$ioEnums = [regex]::Matches($generatedHeader,
    '(?m)^typedef enum (cxcore_System_IO_(?:FileMode|FileAccess|FileShare|SeekOrigin|SearchOption|FileAttributes))\s*\{[\s\S]*?^\}\s*\1;')
foreach ($match in $ioEnums) {
    $enumName = $match.Groups[1].Value
    if ($enumName -eq 'cxcore_System_IO_FileAttributes') { continue }
    if ($fallbackHeaders -match "typedef enum\s+$([regex]::Escape($enumName))\b") { continue }
    [void]$overlay.AppendLine($match.Value)
    [void]$overlay.AppendLine("CX_TYPEINFO_DECL($enumName);")
}
foreach ($match in $exceptionTypes) {
    $typeName = $match.Groups[1].Value
    if ($fallbackHeaders -notmatch "(?m)^CX_TYPE_DEF\($([regex]::Escape($typeName))\)\s*\{") {
        [void]$overlay.AppendLine($match.Value)
    }
}
$prototypes = [regex]::Matches($generatedHeader,
    '(?m)^extern CX_CXCORE_API[\s\S]*?;')
foreach ($match in $prototypes) {
    $prototype = $match.Value
    if ($prototype -notmatch '\b(cxcore_System_(?:[A-Za-z0-9_]*Exception|IO_(?:Path|File|Directory(?:Info|Enumerator)?|FileSystemInfo|FileInfo|FileStream))_[A-Za-z0-9_]+)\s*\(') { continue }
    $symbol = $Matches[1]
    if ($fallbackHeaders -match "\b$([regex]::Escape($symbol))\b") { continue }
    $prototype = $prototype.Replace('extern CX_CXCORE_API', 'CX_API')
    [void]$overlay.AppendLine($prototype)
}
foreach ($symbol in @(
    'cxcore_System_IO_DirectoryEnumerator_OpenNative',
    'cxcore_System_IO_DirectoryEnumerator_MoveNextNative',
    'cxcore_System_IO_DirectoryEnumerator_CloseNative',
    'cxcore_System_IO_FileSystemInfo_RefreshNative',
    'cxcore_System_IO_FileSystemInfo_SetTimestampNative',
    'cxcore_System_IO_FileSystemInfo_SetReadOnlyNative')) {
    $nativePrototype = [regex]::Match($generatedHeader,
        "(?ms)^extern [^\r\n]*\b$([regex]::Escape($symbol))\s*\([\s\S]*?^\);")
    if (-not $nativePrototype.Success) { throw "$symbol prototype was not generated." }
    [void]$overlay.AppendLine($nativePrototype.Value)
}
$caseSensitivityPrototype = [regex]::Match($generatedHeader,
    '(?ms)^extern [^\r\n]*\bcxcore_System_IO_DirectoryEntriesEnumerator_IsCaseSensitiveNative\s*\([\s\S]*?^\);')
if (-not $caseSensitivityPrototype.Success) {
    throw 'DirectoryEntriesEnumerator_IsCaseSensitiveNative prototype was not generated.'
}
[void]$overlay.AppendLine($caseSensitivityPrototype.Value)
[IO.File]::WriteAllText((Join-Path $runtimeRoot 'src/cxio.api.h'),
    $overlay.ToString(), [Text.UTF8Encoding]::new($false))

Write-Output "Updated I/O API metadata. Scratch files: $scratch"
