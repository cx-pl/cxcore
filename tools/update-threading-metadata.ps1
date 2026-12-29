param(
    [string] $CompilerDll = (Join-Path $PSScriptRoot '../../cxc/src/CxCompiler/bin/Debug/net10.0/CxCompiler.dll')
)
$ErrorActionPreference = 'Stop'
$runtimeRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$workspaceRoot = (Resolve-Path (Join-Path $runtimeRoot '..')).Path
$fullProject = Join-Path $runtimeRoot 'src/cxcore.cxproj'
& dotnet $CompilerDll --emit-only --cxcore-dir $runtimeRoot --configuration Release --verbosity quiet $fullProject
if ($LASTEXITCODE -ne 0) { throw 'Full cxcore declaration generation failed' }
$fullHeaderPath = Join-Path $runtimeRoot 'src/.obj/cxcore.internal.h'
if (!(Test-Path -LiteralPath $fullHeaderPath)) { throw 'Full cxcore internal header was not generated.' }
$scratch = Join-Path $workspaceRoot '.build/threading-metadata'
$sources = Join-Path $scratch 'sources'
$output = Join-Path $scratch 'generated'
New-Item -ItemType Directory -Path $sources -Force | Out-Null
foreach ($name in @('Thread', 'Mutex', 'AtomicInt')) {
    Copy-Item -LiteralPath (Join-Path $runtimeRoot "src/System/Threading/$name.cx") -Destination $sources
}
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/Threading/Tasks/Task.cx') -Destination $sources
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/Threading/Tasks/TaskScheduler.cx') -Destination $sources
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/Threading/Tasks/TaskHandle.cx') -Destination $sources
Copy-Item -LiteralPath (Join-Path $runtimeRoot 'src/System/Threading/Tasks/TaskHandleWhenAllState.cx') -Destination $sources
Get-ChildItem -LiteralPath (Join-Path $runtimeRoot 'src/System/Threading/Tasks') -Filter '*.cx' -Recurse |
    Copy-Item -Destination $sources
[IO.File]::WriteAllText((Join-Path $sources 'api.cxproj'), "name: cxcore`ntype: Library`n", [Text.UTF8Encoding]::new($false))
& dotnet $CompilerDll -o $output (Join-Path $sources 'api.cxproj')
if ($LASTEXITCODE -ne 0) { throw 'Threading metadata generation failed' }
$metadata = [IO.File]::ReadAllText((Join-Path $output 'cxcore.c'))
foreach ($sourceMapping in @(
    @{ Name = 'Thread'; Path = 'cxcore/src/System/Threading/Thread.cx' },
    @{ Name = 'Mutex'; Path = 'cxcore/src/System/Threading/Mutex.cx' },
    @{ Name = 'AtomicInt'; Path = 'cxcore/src/System/Threading/AtomicInt.cx' },
    @{ Name = 'Task'; Path = 'cxcore/src/System/Threading/Tasks/Task.cx' },
    @{ Name = 'TaskScheduler'; Path = 'cxcore/src/System/Threading/Tasks/TaskScheduler.cx' },
    @{ Name = 'TaskHandle'; Path = 'cxcore/src/System/Threading/Tasks/TaskHandle.cx' },
    @{ Name = 'TaskHandleWhenAllState'; Path = 'cxcore/src/System/Threading/Tasks/TaskHandleWhenAllState.cx' }
)) {
    $scratchSource = (Join-Path $sources ($sourceMapping.Name + '.cx')).Replace('\', '\\')
    $metadata = $metadata.Replace($scratchSource, $sourceMapping.Path)
}
foreach ($sourceFile in Get-ChildItem -LiteralPath (Join-Path $runtimeRoot 'src/System/Threading/Tasks') -Filter '*.cx' -Recurse) {
    $scratchSource = (Join-Path $sources $sourceFile.Name).Replace('\', '\\')
    $sourcePath = ('cxcore/src/System/Threading/Tasks/' + $sourceFile.Name).Replace('\', '\\')
    $metadata = $metadata.Replace($scratchSource, $sourcePath)
}
. (Join-Path $PSScriptRoot 'ConvertTo-CoreMetadataFragment.ps1')
$metadata = ConvertTo-CoreMetadataFragment $metadata
$metadata = $metadata.Replace('#include "cxcore.internal.h"', '#include "cxcore.h"').Replace('CX_CXCORE_API', 'CX_API')
# cxcore itself uses constant producer-local metadata in either link mode;
# consumer DLL metadata is initialized only when CX_DYNAMIC_MODULE is defined.
$metadata = $metadata.Replace('#if !defined(CX_STATIC_LINK)', '#if defined(CX_DYNAMIC_MODULE)')
$generatedHeader = [IO.File]::ReadAllText((Join-Path $output 'cxcore.internal.h'))
$fullGeneratedHeader = [IO.File]::ReadAllText($fullHeaderPath)
$threadingHeaderPath = Join-Path $runtimeRoot 'src/cxthreading.h'
$threadingHeader = [IO.File]::ReadAllText($threadingHeaderPath)
$threadingTypes = [regex]::Matches(
    $fullGeneratedHeader,
    '(?ms)^CX_TYPE_DEF\((cxcore_System_Threading_[A-Za-z0-9_]+)\)\s*\{.*?\};')
foreach ($type in $threadingTypes) {
    $typeName = [regex]::Match($type.Value, 'CX_TYPE_DEF\(([^)]+)\)').Groups[1].Value
    if ($typeName -eq 'cxcore_System_Threading_Tasks_OperationCanceledException') { continue }
    $existing = [regex]::Match(
        $threadingHeader,
        '(?ms)CX_TYPE_DEF\(' + [regex]::Escape($typeName) + '\)\s*\{.*?\};')
    if (!$existing.Success) { throw "No checked-in layout for $typeName." }
    $threadingHeader = $threadingHeader.Replace($existing.Value, $type.Value)
}

$delegateType = [regex]::Match(
    $generatedHeader,
    '(?ms)^#ifndef CX_FUNCTION_TYPE_CX_FN_625ECEEF1946654C\s+.*?^#endif\s*$')
if ($delegateType.Success -and $threadingHeader -notmatch 'CX_FUNCTION_TYPE_CX_FN_625ECEEF1946654C') {
    $callbackAlias = [regex]::Match(
        $threadingHeader,
        '(?m)^typedef CX_FN_136FFEE706DF35B2\s*\r?\n\s*cxcore_System_Threading_Tasks_CancellationCallback;')
    if (!$callbackAlias.Success) { throw 'No cancellation callback alias was found in cxthreading.h.' }
    $threadingHeader = $threadingHeader.Replace(
        $callbackAlias.Value,
        $callbackAlias.Value + "`n" + $delegateType.Value)
}
$delegateTypes = [regex]::Matches(
    $generatedHeader,
    '(?ms)^#ifndef CX_FUNCTION_TYPE_CX_FN_[A-F0-9]+\s+.*?^#endif\s*$')
$missingDelegates = foreach ($delegate in $delegateTypes) {
    if ($threadingHeader -notmatch [regex]::Escape($delegate.Value.Split("`n")[0].Trim())) {
        $delegate.Value
    }
}
if ($missingDelegates) {
    $threadingHeader = $threadingHeader.Replace(
        '#endif // __CX_THREADING_H__',
        (($missingDelegates -join "`n") + "`n`n#endif // __CX_THREADING_H__"))
}

$symbols = @(
    'cxcore_System_Threading_Tasks_TaskHandle_WhenAll',
    'cxcore_System_Threading_Tasks_TaskHandle_WhenAll__2',
    'cxcore_System_Threading_Tasks_TaskHandle_WhenAll__3',
    'cxcore_System_Threading_Tasks_TaskHandleWhenAllState_Task___const_get',
    'cxcore_System_Threading_Tasks_TaskHandleWhenAllState___constructor',
    'cxcore_System_Threading_Tasks_TaskHandleWhenAllState_Start',
    'cxcore_System_Threading_Tasks_TaskHandleWhenAllState_RegisterChild',
    'cxcore_System_Threading_Tasks_TaskHandleWhenAllState_Complete',
    'cxcore_System_Threading_Tasks_TaskState_SetResult',
    'cxcore_System_Threading_Tasks_TaskState_Value___const_get',
    'cxcore_System_Threading_Tasks_TaskState_Exception___const_get',
    'cxcore_System_Threading_Tasks_CancellationToken___constructor',
    'cxcore_System_Threading_Tasks_CancellationTokenRegistration___constructor')
$missingPrototypes = [Collections.Generic.List[string]]::new()
foreach ($symbol in $symbols) {
    $escapedSymbol = [regex]::Escape($symbol)
    $prototype = [regex]::Match(
        $fullGeneratedHeader,
        '(?ms)^extern [^;]*?' + $escapedSymbol + '\([^;]*?\);')
    if (!$prototype.Success) { throw "No generated declaration for $symbol." }
    $normalizedPrototype = ($prototype.Value -replace '[ \t]+(?=\r?\n)', '').Replace(
        'CX_CXCORE_API', 'CX_API')
    $existing = [regex]::Match(
        $threadingHeader,
        '(?ms)^(?:extern\s+)?(?:CX_API\s+)?[^;]*?' + $escapedSymbol + '\([^;]*?\);')
    if ($existing.Success) {
        $threadingHeader = $threadingHeader.Replace($existing.Value, $normalizedPrototype)
    } else {
        $missingPrototypes.Add($normalizedPrototype)
    }
}
if ($missingPrototypes.Count -gt 0) {
    $fragment = ($missingPrototypes -join "`n") + "`n`n"
    $threadingHeader = $threadingHeader.Replace(
        '#endif // __CX_THREADING_H__',
        $fragment + '#endif // __CX_THREADING_H__')
}
$noopCallbackPrototype = 'CX_API void cxcore_System_Threading_Tasks_CancellationTokenSource_NoopCancellationCallback(void);'
if ($threadingHeader -notmatch [regex]::Escape('cxcore_System_Threading_Tasks_CancellationTokenSource_NoopCancellationCallback')) {
    $threadingHeader = $threadingHeader.Replace(
        '#endif // __CX_THREADING_H__',
        $noopCallbackPrototype + "`n`n#endif // __CX_THREADING_H__")
}
[IO.File]::WriteAllText((Join-Path $runtimeRoot 'src/cxthreading.metadata.c'), $metadata, [Text.UTF8Encoding]::new($false))
$threadingHeader = $threadingHeader.Replace("`r`n", "`n")
[IO.File]::WriteAllText($threadingHeaderPath, $threadingHeader, [Text.UTF8Encoding]::new($false))
Write-Output "Updated threading metadata from the CX declarations. Scratch files: $scratch"
