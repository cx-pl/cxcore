#!/usr/bin/env python3
"""Generate the compact UTS #46 mapping tables used by cxcore Uri."""

from __future__ import annotations

import argparse
from pathlib import Path


STATUS_VALUES = {
    "mapped": 1,
    "ignored": 2,
    "disallowed": 3,
    "deviation": 4,
}


def parse_table(path: Path) -> tuple[list[tuple[int, int, int, int, int]], list[int]]:
    entries: list[tuple[int, int, int, int, int]] = []
    mapping_points: list[int] = []
    previous_end = -1

    for line_number, original_line in enumerate(
        path.read_text(encoding="utf-8").splitlines(), start=1
    ):
        line = original_line.split("#", 1)[0].strip()
        if not line:
            continue

        columns = [column.strip() for column in line.split(";")]
        if len(columns) < 2:
            raise ValueError(f"{path}:{line_number}: malformed mapping row")

        code_range = columns[0].split("..", 1)
        start = int(code_range[0], 16)
        end = int(code_range[-1], 16)
        if start != previous_end + 1 or end < start or end > 0x10FFFF:
            raise ValueError(
                f"{path}:{line_number}: ranges must be ordered, contiguous, "
                "and within the Unicode codespace"
            )
        previous_end = end

        status = columns[1]
        if status == "valid":
            continue
        if status not in STATUS_VALUES:
            raise ValueError(f"{path}:{line_number}: unsupported status {status!r}")

        mapping = (
            [int(value, 16) for value in columns[2].split()]
            if status == "mapped"
            else []
        )
        if any(value < 0 or value > 0x10FFFF for value in mapping):
            raise ValueError(f"{path}:{line_number}: mapping is outside Unicode")
        if len(mapping) > 0xFF:
            raise ValueError(f"{path}:{line_number}: mapping exceeds table field width")
        offset = len(mapping_points)
        mapping_points.extend(mapping)
        entries.append((start, end, offset, len(mapping), STATUS_VALUES[status]))

    if previous_end != 0x10FFFF:
        raise ValueError(f"{path}: table ends at U+{previous_end:04X}, not U+10FFFF")
    return entries, mapping_points


def emit_header(
    output: Path,
    entries: list[tuple[int, int, int, int, int]],
    mapping_points: list[int],
) -> None:
    lines = [
        "/*",
        " * Generated from Unicode 18.0.0 IdnaMappingTable.txt.",
        " * Source: https://www.unicode.org/Public/18.0.0/idna/IdnaMappingTable.txt",
        " * Unicode terms: https://www.unicode.org/terms_of_use.html",
        " * Regenerate with cxcore/tools/generate_uri_idna_mapping.py.",
        " */",
        "#ifndef CXCORE_URI_IDNA_MAPPING_DATA_H",
        "#define CXCORE_URI_IDNA_MAPPING_DATA_H",
        "",
        "#include <stdint.h>",
        "",
        "struct cx_uri_idna_mapping_entry {",
        "    uint32_t start;",
        "    uint32_t end;",
        "    uint32_t mapping_offset;",
        "    uint8_t mapping_length;",
        "    uint8_t status;",
        "};",
        "",
        "enum {",
        "    CX_URI_IDNA_MAPPED = 1,",
        "    CX_URI_IDNA_IGNORED = 2,",
        "    CX_URI_IDNA_DISALLOWED = 3,",
        "    CX_URI_IDNA_DEVIATION = 4",
        "};",
        "",
        "static const struct cx_uri_idna_mapping_entry cx_uri_idna_entries[] = {",
    ]
    for start, end, offset, length, status in entries:
        lines.append(
            f"    {{0x{start:06X}u, 0x{end:06X}u, {offset}u, {length}u, {status}u}},"
        )
    lines.extend(
        [
            "};",
            "",
            "static const uint32_t cx_uri_idna_mapping_points[] = {",
        ]
    )
    for offset in range(0, len(mapping_points), 8):
        values = ", ".join(f"0x{value:06X}u" for value in mapping_points[offset : offset + 8])
        lines.append(f"    {values},")
    lines.extend(
        [
            "};",
            "",
            "#define CX_URI_IDNA_ENTRY_COUNT \\",
            f"    ((uint32_t)(sizeof(cx_uri_idna_entries) / sizeof(cx_uri_idna_entries[0])))",
            "",
            "#endif",
            "",
        ]
    )
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def main() -> None:
    script_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--source",
        type=Path,
        default=script_dir / "data" / "IdnaMappingTable-18.0.0.txt",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=script_dir.parent
        / "platform"
        / "common"
        / "System"
        / "UriIdnaMappingData.h",
    )
    args = parser.parse_args()

    entries, mapping_points = parse_table(args.source)
    emit_header(args.output, entries, mapping_points)
    print(
        f"Generated {len(entries)} ranges and {len(mapping_points)} mapped scalars "
        f"in {args.output}"
    )


if __name__ == "__main__":
    main()
