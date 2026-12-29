# CX generated-code/runtime ABI

The generated C ABI is experimental. CX has not had a release and does not yet
promise binary compatibility between releases. The current ABI version is 6.
It identifies the C calling conventions, runtime entry points, runtime type
layouts, interface reference representation, reflection layouts, object vtable,
and value boxing helpers exposed through `cx.h` and generated project headers.

Generated C uses complete identifiers with qualified name parts joined by
underscores, for example `cxcore_System_Math_Abs`. Leading underscores within
parts are preserved: the second overload is `cxcore_System_Math_Abs__2`, and
type metadata uses names such as `cxcore_System_Math___typeinfo`. Public C
headers and native implementations use the same spelling. This changes source
notation only; exported symbol names and ABI version remain unchanged.

Runtime ABI checks are implemented in `platform/common/cxabi.c`, and type,
boxing, and reflection helpers in `platform/common/cxtype.c`. The internal GC
coordination header is `platform/common/cxgc.h` and is private to the runtime build.

Generated modules expose immutable native metadata using `struct cx_module_info`
from `cxtypes.h`. Its independent `formatVersion` is 1. Each module exports
`<TOKEN>___module_info` and `__cx_module_info_<TOKEN>()`, with the token matching
the uppercase module token used by initialization. The descriptor contains UTF-8
project metadata, sorted public class/interface, struct, enum, and delegate type pointers,
and sorted project-reference providers. Nested types are included only through
public containing types. Private API-closure types and constructed generic
specializations are excluded. Delegates have the `TYPE_DELEGATE` flag; their
enumeration does not add dynamic invocation support for delegate values.

Accessors return static descriptors without module initialization or managed
allocation. Reference providers allow shared-library imports without mutable
metadata initialization. All descriptor storage belongs to its defining module
and remains valid while that module is loaded. The CX `ModuleInfo.Current()`
intrinsic wraps the calling module's descriptor in a value containing copied
managed strings and a snapshot array of its public `TypeInfo` values. The value
retains a private native descriptor pointer for `ReferenceCount`,
`GetReference(index)`, and `VersionText`. The numeric `VersionInfo` fields contain
up to four leading dotted components; `VersionText` preserves the full project
version. Invalid reference indices throw a catchable CX exception. Adding the
private pointer changes the `ModuleInfo` value layout; rebuild
clients against the updated core header.

The descriptor includes annotation applications. An application
identifies the declaring type, reflected function index, parameter index, target,
member name, and module-qualified annotation type name. A function or parameter
index of -1 means that index does not apply; the target distinguishes type,
field, property, function, constructor, parameter, and return applications.
Arguments preserve bound constant expressions and constructor defaults as UTF-8
text. `ModuleInfo.AnnotationCount` and `GetAnnotation(index)` copy these into
managed `AnnotationInfo` snapshots, including name/expression arrays. Out-of-range
indices throw a catchable exception. Annotation constructors are never invoked
by metadata access.

Each annotation argument includes a constant-value provider. It
returns typed boxed scalar/enum values, managed strings, or null and never
constructs annotation objects. `AnnotationInfo.ArgumentValues` is a managed
object-array snapshot.
String providers use explicit byte lengths and preserve embedded nulls and UTF-8
bytes. Numeric defaults retain the constructor parameter's type and range.
Generated modules check `CX_MODULE_METADATA_FORMAT_VERSION` at compilation;
regenerate older C output when changing metadata headers. The `AnnotationInfo`
value layout now includes its argument-value array, so rebuild clients as well.

The descriptor includes per-function array readers and closed generic argument providers.
`ModuleInfo.GetGenericArguments(type)` returns argument snapshots for constructed
types used by that module, or an empty array when no entry exists.
`TypeInfo.GetInterfaces()` snapshots the runtime interface map. Shared-module
initialization includes non-generic interfaces on closed generic classes.
`CanReadFunctionArray` and `GetFunctionArrayElementType` inspect supported array
return signatures. `ReadFunctionArray(owner, index, value, maximumLength)` checks
the exact array element key and bound before making an `object[]` snapshot;
value elements are boxed with canonical descriptors, reference elements retain
their objects, and interface elements retain the original object or owning box.
Unsupported signatures, mismatched arrays, null, and excessive lengths throw
catchable exceptions. These operations do not invoke the reflected function.
The `ModuleInfo` snapshot/read methods carry the trusted `NoEscape` contract
because they synchronously inspect their inputs and retain no argument; returned
strings, metadata structs, or arrays are allocated/copied in the active context
and may themselves be arena-scoped.

The descriptor includes an annotation-source table indexed like the annotation table.
`AnnotationInfo.SourceFile`, `SourceLine`, and `SourceColumn` identify the application.
An absent source table exposes an empty file and zero coordinates. The managed
`AnnotationInfo` value layout includes these fields, so rebuild all clients.

Format 1 is the complete current layout, including all of these tables. The
runtime accepts only the current format; it does not interpret earlier layouts
that used the same version number. Regenerate generated C and metadata sidecars
and rebuild clients together when updating these contracts.

`TypeInfo` now retains a private defining-module pointer. `GetModule()` wraps that
module's descriptor, including for private declarations and closed generic types
instantiated by consumers; arrays/nullable storage belong to `cxcore`. A default or
externally fabricated type without module metadata raises a catchable exception.
This extends the `TypeInfo` value layout under the experimental ABI policy:
regenerate and rebuild all generated modules and runtime together. Native-only
`cxcore` publishes its checked-in public runtime types through the same exports.

Peer static libraries may instantiate the same closed generic type independently.
Their header layouts use a stable include guard, and the metadata name/namespace,
vtable/interface tables, and TypeInfo data use `CX_GENERIC_DATA` link-once storage
(MSVC selectany or GCC/Clang weak data). One definition is retained for the stable
closed identity. Shared module definitions keep ordinary data linkage.

`TypeInfo.GetFunction(index)` copies a function's metadata from the runtime
function table; indices match `AnnotationInfo.FunctionIndex`. `CanInvokeFunction`
reports whether a compiled invocation adapter exists. `InvokeFunction` dispatches
by index and validates the target, required argument array, argument count, and
runtime argument types. A zero-argument call supplies an empty array; a missing
array throws `ArgumentNullException` at the native boundary.
Invalid indices, missing adapters, mismatched targets, and incompatible arguments
throw catchable CX exceptions. Safe CX `InvokeFunction` represents a void result
as an absent `object?`; exceptions from invoked code propagate normally.
`GetFunctionCount` exposes the table size.
The native invocation boundary rejects missing function, invoker, or return-type
metadata before dispatch and rejects a null boxed result for every non-void
signature, including constructors whose adapter must return the created object.
Before exposing a managed non-void result, it also checks that reference,
interface, array, and delegate objects are assignable to the reflected return
type, and that boxed struct, enum, and nullable results have the exact reflected
type identity. A mismatch throws `InvalidOperationException`. Reflected raw
native values without managed type metadata remain governed by their explicit
native contract.
Synchronous TypeInfo metadata queries and parameterless `CreateInstance()` are
marked `NoEscape`: they do not retain the TypeInfo receiver or other inputs.
Returned strings, arrays, metadata structs, and created objects are allocated
in the active context and can be arena-scoped.

`TypeInfo.ConvertValue(value)` preserves compatible references and exact value
types. Numeric conversion checks integral target ranges without passing through
floating point, rejects negative-to-unsigned and floating-point-to-integral conversion,
and checks finite floating-point ranges before narrowing. Bool, char, and enum
values require matching types. Converted numeric boxes retain canonical core
type descriptors rather than pointers to temporary `TypeInfo` snapshots.

An interface reference contains its dispatch vtable, receiver pointer, and an
optional owning object. For a boxed value type, the receiver points to the
boxed payload while the owner keeps the managed box available and allows casts
back to `object`. The owner is null for ordinary compiler-created class and
unboxed-struct interface references.

## Runtime types and casts

Class type information contains a base-type link and, when needed, a map from
implemented interface type information to the concrete interface vtable.
Concrete interface vtables identify the dynamic class in slot zero. Runtime
type tests and casts use these tables to recover the original object pointer
and the correct interface dispatch table.

Checked casts preserve null. A failed non-null checked cast raises
`System.InvalidCastException` at the managed boundary; type tests return false
for null. Safe casts use the separate helpers described below and return null
on failure. This behavior does not recover from arbitrary native memory faults.

The canonical `TypeInfo` address, hash, flags, size, base-type link, and generic
arity form the read-only identity layer. Type hashes derive from the
module-qualified nested type name plus a backtick and generic arity when nonzero.
Native `cx_reflection_*` accessors expose interface, field, function, and parameter
tables and support invocation through compiled adapters. Enumerate base-class
fields through the base type's table. Static fields use
`CX_REFLECTION_NO_OFFSET`; non-virtual functions use `CX_REFLECTION_NO_SLOT`.
Metadata mutation and dynamic generic construction are not supported.

## Value representations

`cx_decimal` is a 16-byte value with three 32-bit coefficient words (`lo`,
`mid`, `hi`) and a flags word. Flags bit 31 is the sign, bits 16–23 hold a scale
from 0 to 28, and other bits are zero. Its runtime type is `System.Decimal`.
`cxruntime.h` declares arithmetic, comparison, checked conversions, parsing,
and formatting helpers, implemented in `platform/common/System/Decimal.c`.
Wide integer intermediates avoid binary floating point
in decimal arithmetic and round only once, using nearest with ties to even.

The `cx_safe_cast_*` helpers evaluate their input once and return canonical null
references on failure, including all-zero interface references. Nullable safe
unboxing copies an exact type/size match into managed nullable storage.
Generated arrays keep an immutable element-identity key in their inherited
Object `_box` slot (which is otherwise unused for array objects); this preserves
array cast identity across modules without changing the array layout.
`cx_array_with_type` attaches that key to newly generated arrays.

`typeof` consumes the existing TypeInfo ABI. `cx_typeof_array` and
`cx_typeof_nullable` construct distinct identities and retain the argument's
metadata in `GenericParams`. Generated array type queries use
`cx_typeof_array_with_key` to register the same immutable element-identity key
used by array casts. `TypeInfo.CreateInstance(arguments)` uses that metadata to
construct arrays only when zero initialization satisfies the element-nullability
contract; nullable-element arrays receive absent slots, while non-null element
arrays require an initializer unless their requested length is zero. Reflection
array item reads use the constructed element metadata and return absent nullable
slots as absent objects. TypeInfo's private `RuntimeTypeInfo` pointer is
ordinary C storage so complete TypeInfo values can be copied and assigned;
the CX field remains inaccessible to consumers.

`cx_box_value` retains already-durable TypeInfo directly and copies a
non-durable TypeInfo value into GC-managed storage before retaining it in the
box. This allows callers to box values with a temporary constructed TypeInfo
without retaining a pointer to the caller's stack. The copy uses GC reference
barriers for TypeInfo members, so arena-scoped generic-argument metadata cannot
escape into a durable box.

## Version checks

The public umbrella header `include/cx.h` includes the ABI version definition
from `cxdefs.h` and the `cx_runtime_abi_version()` / `cx_runtime_require_abi()`
declarations from `cxruntime.h`. `cxcore` publishes the
same number as the CMake variable `CXCORE_ABI_VERSION`. Generated projects
require ABI 6 at C compile time and reject a different CMake runtime ABI during
configuration. Generated executable entry points and dynamic module
initializers also ask the loaded runtime to verify the ABI before CX code runs.
This catches stale or mismatched dynamic runtimes at startup; a runtime that
does not export the version-check function fails to link or load.

## Versioning policy

The ABI version is an integer. While CX remains in early alpha and before its
first release, ABI changes may increment it without release compatibility
guarantees. Once compatibility expectations are established, changes that alter
generated C layout, symbol signatures, calling conventions, type identity, or
runtime behavior relied on by generated code must follow an explicit versioning
policy. The compiler's generated-code requirement and `cxcore`'s header,
runtime, and CMake version must be updated together.

ABI 3 extended the ABI 2 reflection field descriptor with the generic type
parameter index used by an open `Nullable<T>` field. Closed layouts identify
which type argument supplies the nullable payload; this lets runtime layout
validation and copying resolve `Pair<T, U>` fields such as `U?` correctly.
`CX_REFLECTION_NO_GENERIC_PARAMETER` marks fields that do not use an open
generic payload. The descriptor also includes a byte size and flags for raw
pointers, function values, nullable values, and opaque bytes.
Runtime value copying uses these descriptors to traverse managed references in
nested structs and to reject fields whose layout metadata is missing or
inconsistent. Exception frames include arena and durable-context checkpoints
so a catch transfer can unwind allocation scopes entered after the frame.
Reflected native-layout field descriptors include pointer offsets that are
checked by the native-value copy barrier; incomplete projections use a
conservative stack-only copy and cannot be published into longer-lived storage.
The descriptor size change was ABI-incompatible: ABI 3 generated artifacts
cannot be loaded with ABI 4 runtime code.

ABI 4 changes `Task<T>` result storage from raw `T` plus a separate presence
flag to `T?`. Faulted and canceled tasks clear the result slot, and completed
result reads check its tagged optional representation. This changes generic
task layout and reflection metadata. Regenerate CX C metadata and rebuild
`cxcore` plus all dependent modules and packages with the matching ABI 4
compiler/runtime pair.

ABI 5 changes `FieldInfo.Type` to `TypeInfo?`, following the ABI 4 `Task<T>`
result storage change. `TypeInfo.GetFields()` returns an
absent type for native-layout fields, whose descriptors are not CX TypeInfo
values, while malformed managed-field descriptors throw. This changes the
reflected `FieldInfo` layout; regenerate CX metadata and rebuild `cxcore`, the
compiler, and dependent modules/packages with the matching ABI 5 pair.

ABI 6 changes `Task<T>` and `ReusableValueTaskSource<T>` from nullable result payloads to a presence tag plus direct inline `T` storage. Result values are cleared through the GC-aware generic field barrier when a task faults, is canceled, or a reusable source resets. Generic tasks also share the exception and continuation slot while pending or faulted, reducing completed task allocation size. These public generic layouts are incompatible with ABI 5; regenerate CXCore metadata and rebuild the compiler, CXCore, CXNet, and every dependent module/package as one ABI 6 set.

`TaskRuntime_GetFaultException` is valid only after a task is known to be faulted and its fault exception is present. Successful and canceled task observation must follow the corresponding state path instead of reading the shared exception/continuation slot as an exception.

The in-development ABI 2 exception layout added a managed `_stackTrace`
reference to the base `System.Exception` layout. The CX project is unpublished;
compiler, generated core, and dependent artifacts are rebuilt together. This
layout is not a compatibility promise for external binaries.

The collector uses explicit native worker attachment and cooperative
collection. Native C static roots must be registered, and modules with
registered roots cannot be unloaded. Generated CX workers and `System.Threading`
APIs now use the shared runtime and cooperative safepoints;
see [threading-gc-design.md](threading-gc-design.md). Stack scan boundaries use
a separate non-inlined platform capture below the caller's complete frame,
including saved nonvolatile registers. Collection, cooperative waits, blocking
operations, and reentrant native calls share this rule; a local-variable address
is insufficient on optimized MSVC x86 builds. Keep the ABI
experimental until the supported threading, safepoints, and native interop
contracts are sufficient for a stable compatibility promise. A future stable
ABI should also record architecture, compiler/toolchain, and platform
constraints explicitly.

ABI 2 changes `Nullable<T>` from a one-pointer value to a presence byte and
payload pointer. The compiler, `cxcore`, generated modules, and dependent
packages must be rebuilt together. Compiler lowering and runtime value copying
now use the explicit tag, and absent payloads are cleared during GC-aware value
copies, preserving reference identity and independently copying struct and
interface payloads. Nullable payload initialization and native boundary validation still
need the remaining Milestone 27 migration. The unsafe public constructor and
setter and the untyped storage copier have been removed. The normative rules are in
[`null-safety-design.md`](../../cxc/docs/null-safety-design.md).
`cx_nullable_create_generic_nested_value` constructs the runtime `TypeInfo` for
a nested nullable payload from a closed generic receiver's argument metadata,
then copies the wrapper to owned GC-managed storage. Its positive nesting-depth
argument describes how many `Nullable` layers wrap the generic argument; an
unresolved argument or missing payload address is invalid.
The compiler's checked `Nullable<T>.Value` lowering currently calls the
additional `cxcore_System_Nullable_GetValueChecked` runtime entry point, passing
the nullable value by address. Generated C headers carry this declaration so
cross-module callers do not assume an integer return type. This entry point is
part of ABI 2; generated code and `cxcore` must be rebuilt together so callers
agree on the tagged struct layout. The exported `Nullable<T>.Value` accessor
uses the erased generic return cell to return the checked payload pointer; it
does not copy the nullable wrapper into the result cell.

Nullable safe casts between managed reference optionals use
`cx_nullable_safe_cast_reference`. It returns an absent wrapper when the source
is absent or the cast fails, preserves reference identity for class payloads,
and stores interface payloads in owned GC-aware storage. Array casts pass the
target's closed array type key. `cx_nullable_safe_unbox` maps an absent source
or a nonmatching boxed value to an absent target wrapper; successful extraction
uses typed owned payload storage. These are compiler runtime helpers and must
not be used with borrowed payload pointers. The tagged wrapper and these helper
contracts require generated code and `cxcore` to be rebuilt together under the
current ABI 6.
Nullable interface-to-object upcasts use `cx_nullable_interface_to_object`:
absence stays absent, class references preserve identity, boxed value types
reuse their owner, and an ownerless value-type interface receiver is copied
into a managed box before the object wrapper is returned.

Reflection conversion recognizes closed `System.Nullable<T>` TypeInfo. A null
object slot becomes a boxed absent wrapper; a present class/interface or value
argument becomes a boxed wrapper with a GC-visible payload. Generated reflection
invokers unbox nullable parameters and box nullable results using the closed
wrapper TypeInfo. Nonnullable reflection parameters continue to reject null.
Nested `Nullable<Nullable<T>>` boxing and safe unboxing preserve absent outer,
present outer/absent inner, and fully present states. Runtime TypeInfo for these
casts is constructed in generated function bodies, not static initializers.
When a nullable value is copied into another managed value, nested value and
interface payload storage is allocated for the destination's owner. This keeps
the payload alive with a durable destination even when the copy occurs inside an
arena scope.

Native interoperability adds fixed UTF-16 wchar/WideString metadata, owned
native buffers, typed C function pointers, native loaders, callback registrations
and a reentrant native-call GC boundary. This remains a pre-release experimental
ABI: rebuild generated code and runtime together when layouts change. SDK records
use their C layout without CX headers; native functions never use managed delegate
or boxing representations. Supported foreign ABIs are MSVC Windows x86/x64 and
GCC/Clang Linux x64. Future stable compatibility changes must increment the version
and publish platform/toolchain constraints. See
[native-interop-design.md](native-interop-design.md) for the complete contract.
`cxruntime.h` also declares the callback-registration and native-library loader
helpers called directly by emitted C. They must be visible to consumer modules;
keeping their declarations only in `cxcore`'s private header can truncate returned
registration pointers on 64-bit builds that accept an implicit `int` declaration.

Task support includes generated continuations, typed `Task<T>` result storage,
by-value `ValueTask<T>`/`ValueTask` records, iterator state-machine classes, and
executor entry points under the same experimental ABI version. These layouts
are not a promise of compatibility across compiler/runtime revisions. Generated
modules, `cxcore`, and libraries such as `cxnet` must be rebuilt together. The
initial executor is cooperative and single-threaded. Its external-event API
accepts opaque contexts and provider wait functions; providers only report
readiness, and the executor dispatches callbacks on its owner thread. Socket
registrations, polling, and Winsock initialization/linkage belong to `cxnet`;
`cxcore` has no networking dependency. Native socket handles transferred into
`System.Net.Sockets.Socket` are owned by that wrapper until disposal. See
[`coroutines-design.md`](../../cxc/docs/coroutines-design.md) and
[`task-performance-design.md`](../../cxc/docs/task-performance-design.md) for
the supported async forms and allocation contracts.

## Monotonic timing

`System.Diagnostics.MonotonicClock.GetMicroseconds()` returns an unsigned elapsed-time
reading with an unspecified origin. Windows uses QueryPerformanceCounter/Frequency;
Linux uses clock_gettime(CLOCK_MONOTONIC). Readings are independent of wall-clock
adjustments, may be equal at microsecond resolution, and are not UTC timestamps.
Windows splits whole seconds before scaling to avoid intermediate overflow on long
uptimes. An unavailable OS clock throws a catchable exception.

The ABI 2 nullable storage declaration in cxruntime.h uses the same opaque cx_ptr TypeInfo parameter as generated CX headers. The runtime header also declares cx_reflection_copy_type_info, which generated closed generic metadata uses to copy TypeInfo arrays through GC barriers. Linux x64 static/shared and Windows x86 static/shared cxcore Release compile/link gates pass after this declaration alignment; runtime and GC acceptance remains separate.

After the enumerator current-slot cleanup, the regenerated cxcore ABI 2 source compiles and links in Linux x64 static/shared and Windows x86 static/shared Release configurations (BUILD_TESTING=OFF). This establishes compile compatibility only; runtime and GC behavior were not exercised.
