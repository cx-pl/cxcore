
Windows x86 compile follow-up (2026-11-29): fresh MSVC Win32 Release static and shared cxcore builds compile and link with ABI 2 (BUILD_TESTING=OFF). This does not establish runtime, GC, CTest, dependent-package, or Linux acceptance.

Open generic interface nullable lifts now use a dedicated runtime storage helper, because their generic interface TypeInfo may not exist as a closed static descriptor. The helper validates the interface instance/vtable pair and copies through the GC interface barrier. Release compiler and cxcore plus Windows x86 static/shared builds compile with the updated emitter; runtime and GC behavior remain unverified.

Nullable GC copies now fall back to the nullable descriptor's owning module to resolve its closed T argument when direct GenericParams is absent. Payload copying still fails fast if the descriptor cannot resolve exactly one argument, so an open or corrupt layout is never guessed. Windows x86 static/shared Release builds compile; GC behavior has not been exercised.

Interface-reference stores now reject partial instance/table pairs and orphan owners. The all-zero pair remains valid for clearing storage. Nullable interface payload creation and present nullable-interface copies require a nonzero instance and vtable. Compile evidence exists for cxcore and Windows x86 static/shared; runtime/GC behavior remains unverified.

The dictionary spare-capacity migration now uses TKey? and TValue? arrays, with checked extraction for active entries and absent writes on removal/clear. The enumerator snapshots nullable slot arrays and reads only entries in its captured count. Release cxcore/cxtests project compiles and Windows x86 static/shared compile gates pass; runtime/GC behavior remains unverified.

Platform compile follow-up: ABI 2 cxcore Release static/shared builds now compile and link on Linux x64 (GCC 11.4 under WSL) and Windows x86 (MSVC 19.51), with BUILD_TESTING=OFF. The Linux build caught and fixed a runtime/generated-header signature conflict and a missing generated-TypeInfo copy prototype. No runtime, CTest, or GC result is implied.

The List<T> spare-capacity migration now uses nullable storage, with checked extraction and absent writes on remove/clear. Release cxcore/cxtests project compiles and Linux x64 and Windows x86 static/shared compile gates pass; runtime/GC behavior has not been exercised.

Enumerator lifetime follow-up: ArrayEnumerator and LinkedListEnumerator clear their cached current element when exhausted or disposed, and ArrayEnumerator releases its source array on disposal. DictionaryEnumerator clears its cached pair on exhaustion/disposal while also releasing its nullable slot arrays. The synchronous query enumerators likewise clear their guarded current slot on disposal. The regenerated cxcore project compiles; runtime/GC behavior was not exercised.

Async enumerator cleanup follow-up: all five async query enumerators that retain a generic current value clear that slot when DisposeAsync begins, before awaiting any upstream disposal; AsyncSelect already had this cleanup. The regenerated cxcore project compiles. No async runtime/GC behavior was exercised.

Enumerator native compile follow-up: after regeneration, cxcore builds as Linux x64 static/shared libraries and Windows x86 static/shared libraries with BUILD_TESTING=OFF. These remain compile/link checks; no CTest, runtime, or GC work was run.

Async enumerator state follow-up: the same five enumerators also clear their cached Current value at the start of each new MoveNextAsync, so both successful and unsuccessful moves begin from absent current state. Release cxcore project compilation and Linux x64/Windows x86 static/shared native builds succeed (BUILD_TESTING=OFF). Runtime interleaving and GC behavior remain unverified.

Dependent-source compile follow-up: `cxtests`, `cxnet`, and `cxdata` compile against regenerated cxcore after the enumerator cleanup. These checks establish source compatibility only; no project tests or runtime checks were run.
