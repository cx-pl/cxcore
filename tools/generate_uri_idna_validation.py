#!/usr/bin/env python3
"""Generate Unicode 18 joining, bidi, and script tables for IDNA checks."""

from __future__ import annotations

import argparse
from pathlib import Path


BIDI_VALUES = {
    "L": 1, "R": 2, "AL": 3, "EN": 4, "ES": 5, "ET": 6,
    "AN": 7, "CS": 8, "NSM": 9, "BN": 10, "B": 11, "S": 12,
    "WS": 13, "ON": 14, "LRE": 15, "LRO": 16, "RLE": 17,
    "RLO": 18, "PDF": 19, "LRI": 20, "RLI": 21, "FSI": 22,
    "PDI": 23,
}
LONG_BIDI_VALUES = {
    "Left_To_Right": "L", "Right_To_Left": "R", "Arabic_Letter": "AL",
    "European_Number": "EN", "European_Separator": "ES",
    "European_Terminator": "ET", "Arabic_Number": "AN",
    "Common_Separator": "CS", "Nonspacing_Mark": "NSM",
    "Boundary_Neutral": "BN", "Paragraph_Separator": "B",
    "Segment_Separator": "S", "White_Space": "WS",
    "Other_Neutral": "ON", "Left_To_Right_Embedding": "LRE",
    "Left_To_Right_Override": "LRO", "Right_To_Left_Embedding": "RLE",
    "Right_To_Left_Override": "RLO", "Pop_Directional_Format": "PDF",
    "Left_To_Right_Isolate": "LRI", "Right_To_Left_Isolate": "RLI",
    "First_Strong_Isolate": "FSI", "Pop_Directional_Isolate": "PDI",
}
JOINING_VALUES = {"U": 0, "R": 1, "L": 2, "D": 3, "T": 4, "C": 5}
SCRIPT_VALUES = {
    "Greek": 1,
    "Hebrew": 2,
    "Han": 3,
    "Hiragana": 4,
    "Katakana": 5,
}


def ranges(values: list[tuple[int, int]]) -> list[tuple[int, int, int]]:
    result: list[tuple[int, int, int]] = []
    for scalar, prop in values:
        if result and result[-1][1] + 1 == scalar and result[-1][2] == prop:
            start, _, previous = result[-1]
            result[-1] = (start, scalar, previous)
        else:
            result.append((scalar, scalar, prop))
    return result


def parse_bidi(path: Path) -> list[tuple[int, int, int]]:
    properties = [BIDI_VALUES["L"]] * 0x110000
    for original in path.read_text(encoding="utf-8").splitlines():
        if "@missing:" in original:
            row = original.split("@missing:", 1)[1].split("#", 1)[0]
        else:
            row = original.split("#", 1)[0].strip()
        if not row:
            continue
        fields = [field.strip() for field in row.split(";")]
        if len(fields) < 2:
            continue
        bounds = fields[0].split("..", 1)
        start, end = int(bounds[0], 16), int(bounds[-1], 16)
        bidi_name = fields[1]
        bidi_short = LONG_BIDI_VALUES.get(bidi_name, bidi_name)
        prop = BIDI_VALUES[bidi_short]
        properties[start : end + 1] = [prop] * (end - start + 1)
    return ranges(list(enumerate(properties)))


def parse_joining_type(path: Path) -> list[tuple[int, int, int]]:
    values: list[tuple[int, int]] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        fields = [field.strip() for field in line.split(";")]
        bounds = fields[0].split("..", 1)
        start, end = int(bounds[0], 16), int(bounds[-1], 16)
        prop = JOINING_VALUES[fields[1]]
        values.extend((scalar, prop) for scalar in range(start, end + 1))
    values.sort()
    return ranges(values)


def parse_scripts(path: Path) -> list[tuple[int, int, int]]:
    values: list[tuple[int, int]] = []
    script_ranges: list[tuple[int, int, str]] = []
    found_scripts: set[str] = set()
    for original in path.read_text(encoding="utf-8").splitlines():
        line = original.split("#", 1)[0].strip()
        if not line:
            continue
        fields = [field.strip() for field in line.split(";")]
        if len(fields) < 2:
            raise ValueError(f"{path}: malformed script row")
        bounds = fields[0].split("..", 1)
        start, end = int(bounds[0], 16), int(bounds[-1], 16)
        if end < start or end > 0x10FFFF:
            raise ValueError(f"{path}: script range is outside the Unicode codespace")
        script_ranges.append((start, end, fields[1]))
    script_ranges.sort()
    previous_end = -1
    for start, end, script in script_ranges:
        if start <= previous_end:
            raise ValueError(f"{path}: script ranges overlap")
        previous_end = end
        if script in SCRIPT_VALUES:
            found_scripts.add(script)
            values.extend((scalar, SCRIPT_VALUES[script]) for scalar in range(start, end + 1))
    missing_scripts = set(SCRIPT_VALUES) - found_scripts
    if missing_scripts:
        raise ValueError(f"{path}: missing required scripts: {sorted(missing_scripts)}")
    values.sort()
    return ranges(values)


def parse_marks(path: Path) -> list[tuple[int, int, int]]:
    values: list[tuple[int, int]] = []
    pending_range: tuple[int, str] | None = None
    for line in path.read_text(encoding="utf-8").splitlines():
        fields = line.split(";")
        if len(fields) < 3:
            continue
        scalar = int(fields[0], 16)
        name = fields[1]
        category = fields[2]
        if name.endswith(", First>"):
            pending_range = (scalar, category)
        elif name.endswith(", Last>"):
            if pending_range is None or pending_range[1] != category:
                raise ValueError(f"{path}: unmatched UnicodeData range end")
            start, first_category = pending_range
            if first_category.startswith("M"):
                values.extend((value, 1) for value in range(start, scalar + 1))
            pending_range = None
        elif category.startswith("M"):
            values.append((scalar, 1))
    if pending_range is not None:
        raise ValueError(f"{path}: UnicodeData range is missing its end")
    values.sort()
    return ranges(values)


def emit(output: Path, bidi, joining, scripts, marks) -> None:
    lines = [
        "/*",
        " * Generated from Unicode 18.0.0 DerivedBidiClass.txt, DerivedJoiningType.txt, Scripts.txt, and UnicodeData.txt.",
        " * Sources: https://www.unicode.org/Public/18.0.0/ucd/extracted/DerivedBidiClass.txt",
        " *          https://www.unicode.org/Public/18.0.0/ucd/extracted/DerivedJoiningType.txt",
        " *          https://www.unicode.org/Public/18.0.0/ucd/Scripts.txt",
        " *          https://www.unicode.org/Public/18.0.0/ucd/UnicodeData.txt",
        " * Unicode terms: https://www.unicode.org/terms_of_use.html",
        " * Regenerate with cxcore/tools/generate_uri_idna_validation.py.",
        " */",
        "#ifndef CXCORE_URI_IDNA_VALIDATION_DATA_H",
        "#define CXCORE_URI_IDNA_VALIDATION_DATA_H",
        "",
        "#include <stdint.h>",
        "",
        "struct cx_uri_idna_property_entry { uint32_t start, end; uint8_t property; };",
        "enum {",
        "    CX_URI_BIDI_L = 1, CX_URI_BIDI_R, CX_URI_BIDI_AL, CX_URI_BIDI_EN,",
        "    CX_URI_BIDI_ES, CX_URI_BIDI_ET, CX_URI_BIDI_AN, CX_URI_BIDI_CS,",
        "    CX_URI_BIDI_NSM, CX_URI_BIDI_BN, CX_URI_BIDI_B, CX_URI_BIDI_S,",
        "    CX_URI_BIDI_WS, CX_URI_BIDI_ON, CX_URI_BIDI_LRE, CX_URI_BIDI_LRO,",
        "    CX_URI_BIDI_RLE, CX_URI_BIDI_RLO, CX_URI_BIDI_PDF, CX_URI_BIDI_LRI,",
        "    CX_URI_BIDI_RLI, CX_URI_BIDI_FSI, CX_URI_BIDI_PDI",
        "};",
        "enum { CX_URI_JOINING_R = 1, CX_URI_JOINING_L, CX_URI_JOINING_D, CX_URI_JOINING_T, CX_URI_JOINING_C };",
        "enum { CX_URI_SCRIPT_GREEK = 1, CX_URI_SCRIPT_HEBREW, CX_URI_SCRIPT_HAN, CX_URI_SCRIPT_HIRAGANA, CX_URI_SCRIPT_KATAKANA };",
        "",
        "static const struct cx_uri_idna_property_entry cx_uri_idna_bidi[] = {",
    ]
    lines.extend(f"    {{0x{a:06X}u, 0x{b:06X}u, {p}u}}," for a, b, p in bidi)
    lines.extend(["};", "", "static const struct cx_uri_idna_property_entry cx_uri_idna_joining[] = {"])
    lines.extend(f"    {{0x{a:06X}u, 0x{b:06X}u, {p}u}}," for a, b, p in joining)
    lines.extend(["};", "", "static const struct cx_uri_idna_property_entry cx_uri_idna_scripts[] = {"])
    lines.extend(f"    {{0x{a:06X}u, 0x{b:06X}u, {p}u}}," for a, b, p in scripts)
    lines.extend(["};", "", "static const struct cx_uri_idna_property_entry cx_uri_idna_marks[] = {"])
    lines.extend(f"    {{0x{a:06X}u, 0x{b:06X}u, {p}u}}," for a, b, p in marks)
    lines.extend([
        "};", "",
        "#define CX_URI_IDNA_BIDI_COUNT ((uint32_t)(sizeof(cx_uri_idna_bidi) / sizeof(cx_uri_idna_bidi[0])))",
        "#define CX_URI_IDNA_JOINING_COUNT ((uint32_t)(sizeof(cx_uri_idna_joining) / sizeof(cx_uri_idna_joining[0])))",
        "#define CX_URI_IDNA_SCRIPT_COUNT ((uint32_t)(sizeof(cx_uri_idna_scripts) / sizeof(cx_uri_idna_scripts[0])))",
        "#define CX_URI_IDNA_MARK_COUNT ((uint32_t)(sizeof(cx_uri_idna_marks) / sizeof(cx_uri_idna_marks[0])))",
        "", "#endif", "",
    ])
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def main() -> None:
    root = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bidi-data", type=Path, default=root / "data" / "DerivedBidiClass-18.0.0.txt")
    parser.add_argument("--joining-type", type=Path, default=root / "data" / "DerivedJoiningType-18.0.0.txt")
    parser.add_argument("--scripts", type=Path, default=root / "data" / "Scripts-18.0.0.txt")
    parser.add_argument("--unicode-data", type=Path, default=root / "data" / "UnicodeData-18.0.0.txt")
    parser.add_argument("--output", type=Path, default=root.parent / "platform" / "common" / "System" / "UriIdnaValidationData.h")
    args = parser.parse_args()
    bidi = parse_bidi(args.bidi_data)
    joining = parse_joining_type(args.joining_type)
    scripts = parse_scripts(args.scripts)
    marks = parse_marks(args.unicode_data)
    emit(args.output, bidi, joining, scripts, marks)
    print(f"Generated {len(bidi)} bidi ranges, {len(joining)} joining-type ranges, {len(scripts)} script ranges, and {len(marks)} mark ranges")


if __name__ == "__main__":
    main()
