param([string] $CompilerDll = (Join-Path $PSScriptRoot '../../cxc/src/CxCompiler/bin/Debug/net10.0/CxCompiler.dll'))
$ErrorActionPreference = 'Stop'
$runtimeRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$workspaceRoot = (Resolve-Path (Join-Path $runtimeRoot '..')).Path
$buildRoot = Join-Path $workspaceRoot '.build'
$scratch = Join-Path $buildRoot 'io-metadata'
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null
if (Test-Path -LiteralPath $scratch) {
    $resolvedBuildRoot = [IO.Path]::GetFullPath($buildRoot).TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar
    $resolvedScratch = [IO.Path]::GetFullPath((Resolve-Path -LiteralPath $scratch).Path)
    if (-not $resolvedScratch.StartsWith($resolvedBuildRoot, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to clean metadata scratch outside the workspace build directory: $resolvedScratch"
    }
    Remove-Item -LiteralPath $resolvedScratch -Recurse -Force
}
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
$directoryInfoMetadataSource = [IO.File]::ReadAllText((Join-Path $sources 'DirectoryInfo.cx'))
$directoryInfoMetadataSource = [regex]::Replace($directoryInfoMetadataSource,
    '(?m)^    public DirectoryInfo\? Parent \{ const get \{ return Directory\.GetParent\(_fullName\); \} \}',
    '    public DirectoryInfo? Parent { const get { return null; } }')
[IO.File]::WriteAllText((Join-Path $sources 'DirectoryInfo.cx'),
    $directoryInfoMetadataSource, [Text.UTF8Encoding]::new($false))
# I/O enumeration APIs return this generic interface. Keeping its declaration
# in the metadata project preserves the interface reference ABI in generated C
# while the native fallback metadata records its local closed instantiations.
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/Collections/IEnumerable.cx') -Destination $sources
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/Collections/IEnumerator.cx') -Destination $sources
# The fallback core descriptor contains only the base Exception type. Include
# derived exceptions in this fragment so their TypeInfo and CX constructors are
# present when the generated core source is unavailable.
Get-ChildItem -LiteralPath (Join-Path $runtimeRoot 'src/System') -Filter '*Exception.cx' -Recurse |
    Where-Object {
        $_.Name -notin @('Exception.cx', 'EncodingException.cx', 'OperationCanceledException.cx') -and
        $_.DirectoryName -notmatch '[\\/]DependencyInjection$'
    } |
    Copy-Item -Destination $sources
foreach ($exceptionSource in Get-ChildItem -LiteralPath $sources -Filter '*Exception.cx') {
    $exceptionText = [IO.File]::ReadAllText($exceptionSource.FullName)
    $exceptionText = [regex]::Replace($exceptionText,
        'System\.Exception\.NormalizeMessage\(message,\s*("(?:[^"]|"")*")\)',
        'message ?? $1')
    [IO.File]::WriteAllText($exceptionSource.FullName,
        $exceptionText, [Text.UTF8Encoding]::new($false))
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
foreach ($sourcePath in @(
    'src/System/Environment.cx', 'src/System/IDisposable.cx',
    'src/System/IO/TextReader.cx', 'src/System/IO/TextWriter.cx')) {
    Copy-Item -LiteralPath (Join-Path $runtimeRoot $sourcePath) -Destination $sources
}
foreach ($sourcePath in @(
    'StreamReader.cx', 'StreamWriter.cx', 'StringReader.cx', 'StringWriter.cx')) {
    Copy-Item -LiteralPath (Join-Path $runtimeRoot "src/System/IO/$sourcePath") -Destination $sources
}
[IO.File]::WriteAllText((Join-Path $sources 'DateTime.cx'), @'
namespace System;
public struct DateTime {
    private long _milliseconds;
    private short _offset;
    public extern constructor(long milliseconds, short offset);
    public long Milliseconds { extern const get; }
}
'@, [Text.UTF8Encoding]::new($false))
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
    public constructor(string path) {
        _handle = OpenNative(path);
        _path = path;
        _currentName = "";
        _currentIsDirectory = false;
        _currentIsLink = false;
        _finished = false;
        _disposed = false;
    }
    private static extern ptr OpenNative(string path);
    private static extern bool MoveNextNative(ptr handle, string path, DirectoryEnumerator owner);
    private static extern void CloseNative(ptr handle, string path);
    public string PathValue { const get { return _path; } }
    public string CurrentName { const get { return _currentName; } }
    public bool CurrentIsDirectory { const get { return _currentIsDirectory; } }
    public bool CurrentIsLink { const get { return _currentIsLink; } }
    public bool MoveNext() { return false; }
    public void Dispose() {}
}
'@
    'DirectoryEntriesEnumerable' = @'
namespace System.IO;
internal final class DirectoryEntriesEnumerable : System.Collections.IEnumerable<string> {
    private string _path;
    private string _pattern;
    private int _kind;
    private bool _recursive;
    public constructor(string path, string pattern, int kind, bool recursive) {
        _path = path;
        _pattern = pattern;
        _kind = kind;
        _recursive = recursive;
    }
    public System.Collections.IEnumerator<string> GetEnumerator() const {
        return new DirectoryEntriesEnumerator(_path, _pattern, _kind, _recursive);
    }
}
'@
    'DirectoryEntriesEnumerator' = @'
namespace System.IO;
internal final class DirectoryEntriesEnumerator : System.Collections.IEnumerator<string> {
    private ptr _handle;
    private string _rootPath;
    private string _pattern;
    private int _kind;
    private bool _recursive;
    private bool _finished;
    private bool _disposed;
    private string _current;
    public constructor(string path, string pattern, int kind, bool recursive) {
        _handle = OpenNative(path, pattern, kind, recursive);
        _rootPath = path;
        _pattern = pattern;
        _kind = kind;
        _recursive = recursive;
        _finished = false;
        _disposed = false;
        _current = "";
    }
    private static extern ptr OpenNative(string path, string pattern, int kind, bool recursive);
    private static extern bool MoveNextNative(ptr handle, string rootPath, string pattern, int kind, bool recursive, DirectoryEntriesEnumerator owner);
    private static extern void CloseNative(ptr handle);
    private static extern bool IsCaseSensitiveNative();
    private static char FoldAscii(char value) {
        if (value >= 'a' && value <= 'z') return value - 'a' + 'A';
        return value;
    }
    private static bool MatchesPattern(string value, string pattern) {
        uint valueIndex = 0u;
        uint patternIndex = 0u;
        uint starIndex = 0xFFFFFFFFu;
        uint retryValueIndex = 0u;
        bool caseSensitive = IsCaseSensitiveNative();
        while (valueIndex < value.Length) {
            char valueCharacter = value.Item[valueIndex];
            char patternCharacter = patternIndex < pattern.Length
                ? pattern.Item[patternIndex] : '\0';
            if (!caseSensitive) {
                valueCharacter = FoldAscii(valueCharacter);
                patternCharacter = FoldAscii(patternCharacter);
            }
            if (patternIndex < pattern.Length &&
                (pattern.Item[patternIndex] == '?' || patternCharacter == valueCharacter)) {
                patternIndex += 1u;
                valueIndex += 1u;
            } else if (patternIndex < pattern.Length && pattern.Item[patternIndex] == '*') {
                starIndex = patternIndex;
                patternIndex += 1u;
                retryValueIndex = valueIndex;
            } else if (starIndex != 0xFFFFFFFFu) {
                patternIndex = starIndex + 1u;
                retryValueIndex += 1u;
                valueIndex = retryValueIndex;
            } else {
                return false;
            }
        }
        while (patternIndex < pattern.Length && pattern.Item[patternIndex] == '*') {
            patternIndex += 1u;
        }
        return patternIndex == pattern.Length;
    }
    public string Current { const get { return _current; } }
    public bool MoveNext() {
        if (_finished) return false;
        if (_disposed) throw new System.ObjectDisposedException("DirectoryEntriesEnumerator");
        try {
            while (MoveNextNative(_handle, _rootPath, _pattern, _kind, _recursive, this)) {
                if (MatchesPattern(System.IO.Path.GetFileName(_current), _pattern)) return true;
            }
            _finished = true;
            Dispose();
            return false;
        } catch (System.Exception) {
            Dispose();
            throw;
        }
    }
    public void Dispose() {
        if (_disposed) return;
        _disposed = true;
        if (_handle != null) {
            ptr handle = _handle;
            _handle = null;
            CloseNative(handle);
        }
    }
}
'@
}
foreach ($name in $directoryMetadataSources.Keys) {
    [IO.File]::WriteAllText((Join-Path $sources "$name.cx"),
        $directoryMetadataSources[$name], [Text.UTF8Encoding]::new($false))
}
foreach ($name in @('DirectoryEnumerator', 'DirectoryEntriesEnumerable')) {
    Copy-Item -LiteralPath (Join-Path $runtimeRoot "src/System/IO/$name.cx") `
        -Destination (Join-Path $sources "$name.cx")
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
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/IO/FileSystemInfo.cx') `
    -Destination (Join-Path $sources 'FileSystemInfo.cx')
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
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/IO/Directory.cx') `
    -Destination (Join-Path $sources 'Directory.cx')
$directoryMetadataSource = [IO.File]::ReadAllText((Join-Path $sources 'Directory.cx'))
$directoryMetadataSource = [regex]::Replace($directoryMetadataSource,
    '(?s)    private static string\[\] GetEntries\(.*?\n    \}\n(?=\n    public static IEnumerable<string> EnumerateFiles)',
    '    private static extern string[] GetEntriesNative(string path, string pattern, int kind, SearchOption option);' + "`n")
$directoryMetadataSource = $directoryMetadataSource.Replace('return GetEntries(', 'return GetEntriesNative(')
if ($directoryMetadataSource -match 'private static string\[\] GetEntries\(') {
    throw 'The fallback Directory source still contains its List-backed GetEntries implementation.'
}
[IO.File]::WriteAllText((Join-Path $sources 'Directory.cx'),
    $directoryMetadataSource, [Text.UTF8Encoding]::new($false))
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
$fileInfoMetadataSource = [regex]::Replace($fileInfoMetadataSource,
    '(?ms)^    public FileStream Open\([^)]*\)\s*\{\r?\n.*?^    \}', '')
[IO.File]::WriteAllText((Join-Path $sources 'FileInfo.cx'),
    $fileInfoMetadataSource, [Text.UTF8Encoding]::new($false))
[IO.File]::WriteAllText((Join-Path $sources 'api.cxproj'),
    "name: cxcore`ntype: Library`n", [Text.UTF8Encoding]::new($false))
& dotnet $CompilerDll --emit-only -o $output (Join-Path $sources 'api.cxproj')
if ($LASTEXITCODE -ne 0) { throw 'I/O metadata generation failed.' }

$metadata = [IO.File]::ReadAllText((Join-Path $output 'cxcore.c'))
$sourceRoot = Join-Path $runtimeRoot 'src'
$sourcePathByName = @{}
foreach ($originalSource in Get-ChildItem -LiteralPath $sourceRoot -Filter '*.cx' -Recurse) {
    if (-not $sourcePathByName.ContainsKey($originalSource.Name)) {
        $sourcePathByName[$originalSource.Name] = $originalSource.FullName
    }
}
foreach ($sourceFile in Get-ChildItem -LiteralPath $sources -Filter '*.cx') {
    if (-not $sourcePathByName.ContainsKey($sourceFile.Name)) { continue }
    $scratchPath = $sourceFile.FullName.Replace('\', '\\')
    $relativePath = [IO.Path]::GetRelativePath($sourceRoot,
        $sourcePathByName[$sourceFile.Name]).Replace('\', '/')
    $metadata = $metadata.Replace($scratchPath, "cxcore/src/$relativePath")
}
. (Join-Path $PSScriptRoot 'ConvertTo-CoreMetadataFragment.ps1')
$metadata = ConvertTo-CoreMetadataFragment $metadata
$metadata = $metadata.Replace('#include "cxcore.internal.h"', '#include "cxcore.h"')
$metadata = $metadata.Replace('CX_CXCORE_API', 'CX_API')
$metadata = $metadata.Replace('#if !defined(CX_STATIC_LINK)', '#if defined(CX_DYNAMIC_MODULE)')
$metadata = $metadata.Replace('__cx_module_init_CXCORE', '__cx_io_init_CXCORE')
$metadata = $metadata.Replace('__cx_module_once_CXCORE', '__cx_io_module_once_CXCORE')
$metadata = $metadata.Replace('__namespace', '__io_namespace')
$metadata = [regex]::Replace($metadata,
    '(?m)^CX_STRING_DEF\(__name_System_(?:Environment|IDisposable),[^\r\n]*\r?\n', '')
$metadata = [regex]::Replace($metadata,
    '(?m)^CX_STRING_DEF\(__name_System_DateTime,[^\r\n]*\r?\n', '')
$directoryInvokerBlocks = [regex]::Matches($metadata,
    '(?ms)^static cx_ptr cxcore_System_IO_Directory___reflection_invoke_[0-9]+\([^;\r\n]*\) CX_MAYBE_UNUSED;\r?\n^static cx_ptr cxcore_System_IO_Directory___reflection_invoke_[0-9]+\([^\r\n]*\)\r?\n\{.*?^\}\r?\n')
$directoryInvokerSource = ($directoryInvokerBlocks | ForEach-Object { $_.Value }) -join ''
$metadata = [regex]::Replace($metadata,
    '(?s)static const cx_reflection_invoker cxcore_System_Environment___reflection_invokers\[\] = \{.*?(?=static const cx_reflection_invoker cxcore_System_IO_Directory___reflection_invokers)', '')
$dateTimeVtableIndex = $metadata.IndexOf('CX_BEGIN_VTABLE_DEF(cxcore_System_DateTime)', [StringComparison]::Ordinal)
$dateTimeBlockStart = $metadata.LastIndexOf(
    '#if defined(_MSC_VER) && defined(CX_DYNAMIC_MODULE)', $dateTimeVtableIndex, [StringComparison]::Ordinal)
$directoryReflectionIndex = $metadata.IndexOf(
    'static const cx_reflection_invoker cxcore_System_IO_Directory___reflection_invokers',
    [StringComparison]::Ordinal)
if ($dateTimeVtableIndex -lt 0 -or $dateTimeBlockStart -lt 0 -or $directoryReflectionIndex -le $dateTimeBlockStart) {
    throw 'Could not isolate the metadata-only DateTime descriptor block.'
}
Write-Output "Preserving $($directoryInvokerBlocks.Count) Directory reflection invokers."
$metadata = $metadata.Remove($dateTimeBlockStart, $directoryReflectionIndex - $dateTimeBlockStart)
$directoryReflectionIndex = $metadata.IndexOf(
    'static const cx_reflection_invoker cxcore_System_IO_Directory___reflection_invokers',
    [StringComparison]::Ordinal)
if ($directoryReflectionIndex -lt 0) { throw 'Directory reflection invokers were lost while removing DateTime metadata.' }
if ($directoryInvokerSource.Length -gt 0) {
    $metadata = $metadata.Insert($directoryReflectionIndex, $directoryInvokerSource)
}
$metadata = [regex]::Replace($metadata,
    '(?m)^\s*__name_System_(?:Environment|IDisposable)\.__base\.__vtable = cxcore_System_String___vtable;\r?\n', '')
$metadata = [regex]::Replace($metadata,
    '(?m)^\s*__name_System_DateTime\.__base\.__vtable = cxcore_System_String___vtable;\r?\n', '')
$metadata = [regex]::Replace($metadata,
    '(?m)^\s*cxcore_System_(?:Environment|IDisposable)___reflection_functions\[[0-9]+\] = .*?\r?\n', '')
$metadata = [regex]::Replace($metadata,
    '(?m)^\s*cxcore_System_DateTime___reflection_(?:fields|params_[0-9]+|functions)\[[0-9]+\] = .*?\r?\n', '')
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
    $typeName = "cxcore_System_IO_$name"
    if ($name -eq 'DirectoryEntriesEnumerator') {
        [void]$overlay.AppendLine(@'
CX_TYPE_DEF(cxcore_System_IO_DirectoryEntriesEnumerator) {
    struct cxcore_System_Object __base;
    cx_ptr _handle;
    struct cxcore_System_String* _rootPath;
    struct cxcore_System_String* _pattern;
    cx_int _kind;
    cx_bool _recursive;
    cx_bool _finished;
    cx_bool _disposed;
    struct cxcore_System_String* _current;
};
'@)
        continue
    }
    $typeDefinition = [regex]::Match($generatedHeader,
        "(?m)^CX_TYPE_DEF\($typeName\)\s*\{[\s\S]*?^\};")
    if ($typeDefinition.Success -and
        $fallbackHeaders -notmatch "(?m)^CX_TYPE_DEF\($([regex]::Escape($typeName))\)\s*\{") {
        [void]$overlay.AppendLine($typeDefinition.Value)
    } else {
        [void]$overlay.AppendLine("CX_STATIC_TYPE_DEF($typeName);")
    }
}
[void]$overlay.AppendLine('CX_STATIC_TYPE_DEF(cxcore_System_Collections_IEnumerable);')
[void]$overlay.AppendLine('CX_API void __cx_io_init_CXCORE(void);')
[void]$overlay.AppendLine('CX_API cx_int cxcore_System_IO_TextReader_ReadCore(struct cxcore_System_IO_TextReader* __this);')
[void]$overlay.AppendLine('struct cxcore_System_IO_MemoryStream;')
$overlay.AppendLine('void cxcore_System_IO_DirectoryEntriesEnumerable___constructor(struct cxcore_System_IO_DirectoryEntriesEnumerable* __this, struct cxcore_System_String* path, struct cxcore_System_String* pattern, cx_int kind, cx_bool recursive);') | Out-Null
$overlay.AppendLine('struct cx_iface_ref cxcore_System_IO_DirectoryEntriesEnumerable_GetEnumerator(const struct cxcore_System_IO_DirectoryEntriesEnumerable* __this);') | Out-Null
$overlay.AppendLine('CX_API cx_bool cxcore_System_IO_DirectoryEntriesEnumerable_HasOnlyFileNameCharacters(struct cxcore_System_String* pattern);') | Out-Null
$overlay.AppendLine('void cxcore_System_IO_DirectoryEntriesEnumerator___constructor(struct cxcore_System_IO_DirectoryEntriesEnumerator* __this, struct cxcore_System_String* path, struct cxcore_System_String* pattern, cx_int kind, cx_bool recursive);') | Out-Null
$overlay.AppendLine('struct cxcore_System_String* cxcore_System_IO_DirectoryEntriesEnumerator_Current___const_get(const struct cxcore_System_IO_DirectoryEntriesEnumerator* __this);') | Out-Null
$overlay.AppendLine('CX_API cx_char cxcore_System_IO_DirectoryEntriesEnumerator_FoldAscii(cx_char value);') | Out-Null
$overlay.AppendLine('CX_API cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_MatchesPattern(struct cxcore_System_String* value, struct cxcore_System_String* pattern);') | Out-Null
$overlay.AppendLine('void cxcore_System_IO_DirectoryEntriesEnumerator_Dispose(struct cxcore_System_IO_DirectoryEntriesEnumerator* __this);') | Out-Null
$overlay.AppendLine('void cxcore_System_IO_DirectoryEnumerator___constructor(struct cxcore_System_IO_DirectoryEnumerator* __this, struct cxcore_System_String* path);') | Out-Null
$overlay.AppendLine('void cxcore_System_IO_DirectoryEnumerator_Dispose(struct cxcore_System_IO_DirectoryEnumerator* __this);') | Out-Null
$overlay.AppendLine('CX_API cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_MoveNext(struct cxcore_System_IO_DirectoryEntriesEnumerator* __this);') | Out-Null
$overlay.AppendLine('CX_API cx_bool cxcore_System_IO_DirectoryEnumerator_MoveNext(struct cxcore_System_IO_DirectoryEnumerator* __this);') | Out-Null
$genericTypeInfoDeclarations = [regex]::Matches($generatedHeader,
    '(?m)^CX_TYPEINFO_DECL\((cx_generic_[A-Za-z0-9_]+)\);')
foreach ($match in $genericTypeInfoDeclarations) {
    [void]$overlay.AppendLine($match.Value)
}
$delegateTypeNames = [regex]::Matches($metadata, '\bCX_FN_[A-F0-9]+\b') |
    ForEach-Object { $_.Value } | Sort-Object -Unique
foreach ($delegateTypeName in $delegateTypeNames) {
    if ($fallbackHeaders -match "\b$([regex]::Escape($delegateTypeName))\b") { continue }
    $delegateType = [regex]::Match($generatedHeader,
        "(?ms)^#ifndef CX_FUNCTION_TYPE_$([regex]::Escape($delegateTypeName))\r?\n.*?^#endif")
    if (-not $delegateType.Success) { throw "Missing generated delegate declaration for $delegateTypeName." }
    [void]$overlay.AppendLine($delegateType.Value)
}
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
$overlay.AppendLine('CX_API cx_bool cxcore_System_IO_Directory_IsRecursive(cxcore_System_IO_SearchOption option);') | Out-Null
$overlay.AppendLine('CX_API struct cx_iface_ref cxcore_System_IO_Directory_Enumerate(struct cxcore_System_String* path, struct cxcore_System_String* pattern, cx_int kind, cxcore_System_IO_SearchOption option);') | Out-Null
foreach ($match in $exceptionTypes) {
    $typeName = $match.Groups[1].Value
    if ($fallbackHeaders -notmatch "(?m)^CX_TYPE_DEF\($([regex]::Escape($typeName))\)\s*\{") {
        [void]$overlay.AppendLine($match.Value)
    }
}
$prototypes = [regex]::Matches($generatedHeader,
    '(?m)^extern CX_CXCORE_API[\s\S]*?;')
foreach ($match in $prototypes) {
    $prototype = $match.Value -replace '(?m)[ \t]+(?=\r?$)', ''
    if ($prototype -notmatch '\b(cxcore_System_(?:[A-Za-z0-9_]*Exception|IO_[A-Za-z0-9_]+)_[A-Za-z0-9_]+)\s*\(') { continue }
    $symbol = $Matches[1]
    if ($fallbackHeaders -match "\b$([regex]::Escape($symbol))\b") { continue }
    $prototype = $prototype.Replace('extern CX_CXCORE_API', 'CX_API')
    [void]$overlay.AppendLine($prototype)
}
$textWrapperHelperPrototypes = [regex]::Matches($generatedHeader,
    '(?ms)^extern (?!CX_CXCORE_API)[^\r\n]*\bcxcore_System_IO_(?:(?:Stream|String)(?:Reader|Writer)|FileSystemInfo)_[A-Za-z0-9_]+\s*\([\s\S]*?^\);')
foreach ($match in $textWrapperHelperPrototypes) {
    if ($fallbackHeaders -match '\b' + [regex]::Escape(($match.Value -replace '(?s).*?\b(cxcore_System_IO_(?:(?:Stream|String)(?:Reader|Writer)|FileSystemInfo)_[A-Za-z0-9_]+)\s*\([\s\S]*', '$1')) + '\b') { continue }
    [void]$overlay.AppendLine(($match.Value -replace '(?m)[ \t]+(?=\r?$)', ''))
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
    [void]$overlay.AppendLine(($nativePrototype.Value -replace '(?m)[ \t]+(?=\r?$)', ''))
}
[void]$overlay.AppendLine('CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetEntriesNative(struct cxcore_System_String* path, struct cxcore_System_String* pattern, cx_int kind, cxcore_System_IO_SearchOption option);')
[void]$overlay.AppendLine('extern cx_ptr cxcore_System_IO_DirectoryEntriesEnumerator_OpenNative(struct cxcore_System_String* path, struct cxcore_System_String* pattern, cx_int kind, cx_bool recursive);')
[void]$overlay.AppendLine('extern cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_MoveNextNative(cx_ptr handle, struct cxcore_System_String* rootPath, struct cxcore_System_String* pattern, cx_int kind, cx_bool recursive, struct cxcore_System_IO_DirectoryEntriesEnumerator* owner);')
[void]$overlay.AppendLine('extern void cxcore_System_IO_DirectoryEntriesEnumerator_CloseNative(cx_ptr handle);')
[void]$overlay.AppendLine('extern cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_IsCaseSensitiveNative(void);')
[IO.File]::WriteAllText((Join-Path $runtimeRoot 'src/cxio.api.h'),
    $overlay.ToString(), [Text.UTF8Encoding]::new($false))

Write-Output "Updated I/O API metadata. Scratch files: $scratch"
