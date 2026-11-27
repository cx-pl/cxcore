# URI design

`System.Uri` is the shared URI reference type in `cxcore`. It gives networking
code one place to parse authorities and components, resolve relative references,
encode component data, and format an absolute URI. HTTP-specific validation and
request construction belong to `cxnet`.

## Current behavior

The current implementation accepts hierarchical absolute references with an
authority (`scheme://authority`), opaque absolute references (`scheme:part`),
and relative references. It exposes the original string, absolute/relative and
opaque state, scheme, opaque part, query, fragment, and formatted absolute URI.
Hierarchical references also expose user information, host, path, effective
port, and default-port state; those properties throw for opaque references.
Scheme and registered-name ASCII letters are lowercased; IPv6 address hex is
lowercased while the case-sensitive zone identifier is preserved. ASCII host
escapes decode percent-encoded unreserved characters and uppercase other
retained escapes. Existing ASCII `xn--` labels are Punycode-decoded and
re-encoded to reject malformed or non-canonical A-labels before the host is
exposed.
Explicit HTTP port 80 and HTTPS port 443 are omitted when formatting. Paths
remove dot segments, and component data is percent-encoded as UTF-8.
`EscapeDataString`, `EscapeUriString`, and `UnescapeDataString` provide
component escaping helpers.

The authority parser handles ASCII registered names and Unicode host labels,
numeric ports from 0 through 65535, bracketed IPv6 literals, IPv4-mapped IPv6
tails, and RFC 6874 `%25`-introduced IPv6 zone identifiers. Unicode host labels
and percent-encoded UTF-8 host octets are encoded with the RFC 3492 Punycode
algorithm, and `Host` and formatted absolute URIs expose their ASCII `xn--`
form. Before splitting labels, the parser applies the pinned [Unicode 18.0.0
UTS #46 mapping table](https://www.unicode.org/Public/18.0.0/idna/IdnaMappingTable.txt)
using nontransitional processing: mapped scalars are
replaced, ignored scalars are removed, disallowed scalars are rejected, and
deviation scalars are preserved. This includes case and compatibility mappings
and the UTS #46 label separators. Escaped host octets pass through strict UTF-8
decoding before mapping and Punycode encoding. ASCII host escapes decode
percent-encoded unreserved characters and uppercase retained escapes. Existing
ASCII A-labels are decoded, mapped, and re-encoded to reject malformed or
non-canonical Punycode. The native fixture accepts a mixed-case canonical
`XN--BCHER-KVA` label and rejects an empty `xn--` payload. Directed rejection
cases also cover a disallowed decoded scalar, invalid Punycode digits, an
ASCII-only non-canonical payload, a surrogate and noncharacter result, and
Punycode arithmetic overflow. These cases pass in Windows x86/x64 MSVC and
Linux x64 GCC static/shared builds. The fixture also verifies
percent-encoded UTF-8 and ASCII-unreserved host normalization, uppercases
retained reserved host escapes, rejects malformed escaped UTF-8, and preserves
IPv6 zone-identifier case. A trailing root dot is retained.
CX strings expose Unicode scalar values through `String.Item`, so supplementary
characters reach the Punycode encoder as scalar values rather than UTF-16
surrogate pairs. The scalar-based native fixture verifies an IDNA-valid
supplementary label at the 63-character A-label limit and rejection at 64,
plus multi-label hostnames at the 253-character unrooted limit, 254-character
rooted limit, and rejection beyond either limit after Punycode conversion.
The updated boundary cases pass in all four Windows x86/x64 static/shared
builds and Linux GCC x64 static; broader mapping and property vectors remain
open.
The Unicode 18 `IdnaTestV2.txt` harness checks 558 accepted DNS-safe host
vectors and rejects 5,248 DNS-shaped vectors carrying bidi, ContextJ,
Punycode/STD3, label-validity, or applicable DNS-length error statuses. The
rejection set includes U+11C3A, a General_Category=Mark scalar whose canonical
combining class is zero. Before the DNS-length adjustment, both URI tests and the
5,208-vector corpus passed all eight Windows x86/x64 and Linux GCC/Clang
static/shared cells, plus strict Linux GCC 11.4 and Clang 14 static/shared
builds. The updated 5,248-vector corpus and both focused tests pass all eight
Windows x86/x64 MSVC and Linux x64 GCC/Clang static/shared cells; the current
Linux reruns use GCC 14.2.0 and Clang 19.1.7. The data-driven corpus excludes
non-host URI
characters, ASCII-only reg-names, and DNS-length-only cases that only exceed
the limit because of a trailing root dot, which this parser preserves; this is
not exhaustive UTS #46 conformance.
Relative resolution covers the normal and abnormal reference examples from RFC
3986 section 5.4, including path merging, absolute paths, network-path
references, query-only, fragment-only, empty references, dot-segment clamping,
and query/fragment data that resembles path syntax. Empty references retain the
base path and query while dropping its fragment. Query and fragment markers
remain distinct even when a question mark occurs inside a fragment.

## Scope and follow-up

This is an initial networking subset, not a complete RFC 3986 implementation.
Relative references cannot be resolved against an opaque base. Host conversion
uses the pinned UTS #46 mapping table before Punycode encoding and round-trip
validates existing ASCII A-labels. Host mapping includes NFC normalization
using generated Unicode 18.0.0 canonical normalization tables. Labels reject
leading Unicode General_Category=Mark scalars, enforce the ContextJ rules for
ZWNJ and ZWJ, and check
all registered ContextO rules for middle dots, script-specific punctuation, and
Arabic digit-set mixing. RFC 5893 bidi label rules apply when the domain
contains right-to-left characters.
IDN labels also enforce the IDNA hyphen-position rules and limit ASCII
characters to letters, digits, and hyphens, including ordinary labels beside
an ASCII A-label. The generated property tables include Unicode 18.0.0
`DerivedJoiningType.txt` so ContextJ checks account for Transparent marks,
including derived values not listed as Arabic shaping characters. Leading-mark
validation uses generated General_Category data from Unicode 18
`UnicodeData.txt`, including marks with combining class zero. The pinned
Unicode data sources are in `cxcore/tools`. IDN hostnames reject
empty labels except for an optional trailing root dot, enforce 63-byte ASCII labels, and
enforce a 254-byte maximum including that optional trailing dot, whether labels
came from Unicode input or ASCII A-labels. Callers should not treat this as full
IDNA validation. The
parser does not yet provide the
full .NET `Uri` API, configurable canonicalization/escaping modes, or exhaustive
malformed-input and RFC resolution conformance coverage. HTTP callers must
reject opaque references and validate that the scheme is `http` or `https`;
URI formatting does not replace HTTP header validation.

The C test `cxcore_uri_tests` covers representative canonicalization,
hierarchical and opaque absolute forms, default ports, IPv6, UTF-8 escaping,
fragment/query separation, RFC 3986 section 5.4 resolution examples, and common
Unicode host labels (`bücher.example`, Japanese labels, and a trailing root
dot). Focused cases now verify fullwidth/case/NFC mapping, valid ZWNJ after a
virama, valid Catalan middle dot, rejected invalid ZWNJ and ContextO uses,
mixed Arabic digit-set rejection, reserved hyphen positions, and canonical
ASCII A-label acceptance/rejection. Additional Unicode 18 UTS #46 vectors
verify fullwidth ASCII and fullwidth separator mapping, ignored soft hyphen
removal, and nontransitional sharp-s preservation in its canonical A-label.
Escaped-host tests cover UTF-8 IDN mapping,
ASCII unreserved decoding, uppercase normalization of retained reserved
escapes, malformed UTF-8 rejection, and preservation of IPv6 zone-identifier
case. ASCII `reg-name` cases now cover underscore labels and the full RFC
sub-delimiter set, including canonical host casing and round-trip formatting;
the Unicode conformance corpus remains scoped to DNS-shaped names. The expanded
fixture passes all eight Windows x86/x64 MSVC and Linux x64
GCC/Clang static/shared cells. Broader UTS #46 mapping/property coverage,
malformed-input and RFC resolution conformance, and wider HTTP integration
evidence remain open.

The `cxcore_uri_idna_dns_vectors` CTest reads the versioned Unicode
18.0.0 `IdnaTestV2.txt` data file and checks canonical output for 558 accepted
DNS-safe vectors plus rejection of 5,248 DNS-shaped IDN/A-label vectors with
implemented UTS #46 error statuses. It passes all eight Windows x86/x64 MSVC
and Linux x64 GCC/Clang static/shared cells; Linux GCC and Clang static/shared
builds also pass strict `-Wall -Wextra -Werror -Wno-unused-value`. The corpus
focuses on DNS-shaped source/output vectors; non-host URI characters, general
ASCII URI reg-names, and DNS-length cases where only a preserved trailing root
dot affects the limit remain outside it. Exhaustive UTS #46 mapping/property
coverage and broader RFC 3986/.NET URI conformance remain open.

The `cxcore_uri_idna_leading_mark_properties` CTest reads the pinned Unicode
18 `UnicodeData.txt` and `IdnaMappingTable.txt`, derives every General_Category
Mark scalar whose nontransitional mapping remains a leading Mark or is
disallowed, and requires rejection when followed by a valid ASCII label
suffix. It checks exactly 2,316 such scalars, including combining marks with
canonical combining class zero. It also verifies that all 263 ignored Mark
scalars canonicalize away, and that the mapped U+0345 starter produces the
expected Punycode host. Across the full Unicode 18 mapping table, it compares
the canonical host for all 6,465 mapped scalars against the table replacement,
checks that all 304 mappings producing non-DNS ASCII are rejected, and checks
that all 294 ignored scalars canonicalize away. It also rejects 1,321 Unicode
scalar endpoints sampled from all disallowed mapping ranges. The CTest passes
in all eight Windows x86/x64 MSVC and Linux x64 GCC/Clang static/shared cells.
Linux GCC and Clang builds use strict warning flags. UTS #46 status/error
coverage beyond these mapping ranges and broader URI conformance remain open.
