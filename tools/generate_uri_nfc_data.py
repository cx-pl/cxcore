#!/usr/bin/env python3
"""Generate Unicode 18 canonical-normalization tables for URI host processing."""

from __future__ import annotations

import argparse
from pathlib import Path


def parse_unicode_data(path: Path):
    combining: list[tuple[int, int]] = []
    decompositions: list[tuple[int, int, int, int]] = []
    pending_range: tuple[int, int] | None = None

    for line in path.read_text(encoding="utf-8").splitlines():
        fields = line.split(";")
        scalar = int(fields[0], 16)
        name = fields[1]
        ccc = int(fields[3])
        if name.endswith(", First>"):
            pending_range = (scalar, ccc)
        elif name.endswith(", Last>"):
            if pending_range and pending_range[1]:
                combining.extend((value, pending_range[1]) for value in range(pending_range[0], scalar + 1))
            pending_range = None
        elif ccc:
            combining.append((scalar, ccc))

        decomposition = fields[5]
        if decomposition and not decomposition.startswith("<"):
            values = [int(value, 16) for value in decomposition.split()]
            if len(values) > 2:
                raise ValueError(f"canonical decomposition longer than two scalars: {fields[0]}")
            decompositions.append((scalar, values[0], values[1] if len(values) > 1 else 0, len(values)))

    return combining, decompositions


def parse_exclusions(path: Path) -> set[int]:
    exclusions: set[int] = set()
    for original in path.read_text(encoding="utf-8").splitlines():
        line = original.split("#", 1)[0].strip()
        if not line:
            continue
        columns = [value.strip() for value in line.split(";")]
        if len(columns) < 2 or columns[1] != "Full_Composition_Exclusion":
            continue
        bounds = columns[0].split("..", 1)
        exclusions.update(range(int(bounds[0], 16), int(bounds[-1], 16) + 1))
    return exclusions


def emit(output: Path, combining, decompositions, exclusions) -> None:
    compositions = [
        (first, second, scalar)
        for scalar, first, second, length in decompositions
        if length == 2 and scalar not in exclusions
    ]
    compositions.sort()
    lines = [
        "/*",
        " * Generated from Unicode 18.0.0 UnicodeData.txt and DerivedNormalizationProps.txt.",
        " * Sources: https://www.unicode.org/Public/18.0.0/ucd/UnicodeData.txt",
        " *          https://www.unicode.org/Public/18.0.0/ucd/DerivedNormalizationProps.txt",
        " * Unicode terms: https://www.unicode.org/terms_of_use.html",
        " * Regenerate with cxcore/tools/generate_uri_nfc_data.py.",
        " */",
        "#ifndef CXCORE_URI_NFC_DATA_H",
        "#define CXCORE_URI_NFC_DATA_H",
        "",
        "#include <stdint.h>",
        "",
        "struct cx_uri_nfc_ccc_entry { uint32_t scalar; uint8_t ccc; };",
        "struct cx_uri_nfc_decomposition_entry { uint32_t scalar, first, second; uint8_t length; };",
        "struct cx_uri_nfc_composition_entry { uint32_t first, second, composed; };",
        "",
        "static const struct cx_uri_nfc_ccc_entry cx_uri_nfc_ccc[] = {",
    ]
    lines.extend(f"    {{0x{s:06X}u, {c}u}}," for s, c in combining)
    lines.extend(["};", "", "static const struct cx_uri_nfc_decomposition_entry cx_uri_nfc_decompositions[] = {"])
    lines.extend(
        f"    {{0x{s:06X}u, 0x{a:06X}u, 0x{b:06X}u, {n}u}},"
        for s, a, b, n in decompositions
    )
    lines.extend(["};", "", "static const struct cx_uri_nfc_composition_entry cx_uri_nfc_compositions[] = {"])
    lines.extend(f"    {{0x{a:06X}u, 0x{b:06X}u, 0x{s:06X}u}}," for a, b, s in compositions)
    lines.extend([
        "};", "",
        "#define CX_URI_NFC_CCC_COUNT ((uint32_t)(sizeof(cx_uri_nfc_ccc) / sizeof(cx_uri_nfc_ccc[0])))",
        "#define CX_URI_NFC_DECOMPOSITION_COUNT ((uint32_t)(sizeof(cx_uri_nfc_decompositions) / sizeof(cx_uri_nfc_decompositions[0])))",
        "#define CX_URI_NFC_COMPOSITION_COUNT ((uint32_t)(sizeof(cx_uri_nfc_compositions) / sizeof(cx_uri_nfc_compositions[0])))",
        "", "#endif", "",
    ])
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def main() -> None:
    script_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unicode-data", type=Path, default=script_dir / "data" / "UnicodeData-18.0.0.txt")
    parser.add_argument("--normalization-props", type=Path, default=script_dir / "data" / "DerivedNormalizationProps-18.0.0.txt")
    parser.add_argument("--output", type=Path, default=script_dir.parent / "platform" / "common" / "System" / "UriNfcData.h")
    args = parser.parse_args()
    combining, decompositions = parse_unicode_data(args.unicode_data)
    exclusions = parse_exclusions(args.normalization_props)
    emit(args.output, combining, decompositions, exclusions)
    print(f"Generated {len(combining)} CCC entries, {len(decompositions)} decompositions, and {sum(1 for d in decompositions if d[3] == 2 and d[0] not in exclusions)} compositions")


if __name__ == "__main__":
    main()
