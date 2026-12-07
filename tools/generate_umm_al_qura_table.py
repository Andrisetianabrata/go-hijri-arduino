"""Regenerate src/UmmAlQuraData.h from the upstream go-hijri table.

Usage:
    python tools/generate_umm_al_qura_table.py
    python tools/generate_umm_al_qura_table.py --source ../go-hijri/ummalqura.go
    python tools/generate_umm_al_qura_table.py --output src/UmmAlQuraData.h

Without --source the script looks for a sibling checkout at
../go-hijri/ummalqura.go and otherwise downloads the pinned upstream file.
"""

import argparse
import re
import urllib.request
from pathlib import Path

UPSTREAM_URL = (
    "https://raw.githubusercontent.com/hablullah/go-hijri/"
    "4f010674d55f2c24b0429a7a5dd70034f3b775ec/ummalqura.go"
)

EXPECTED_COUNT = 1741
EXPECTED_MIN = 28607
EXPECTED_MAX = 79990

MARKER = "var ummalQuraLunationMCJDN = []int64{"


def read_source(path):
    if path is not None:
        return path.read_text(encoding="utf-8")

    sibling = Path(__file__).resolve().parents[2] / "go-hijri" / "ummalqura.go"
    if sibling.is_file():
        print(f"reading {sibling}")
        return sibling.read_text(encoding="utf-8")

    print(f"downloading {UPSTREAM_URL}")
    with urllib.request.urlopen(UPSTREAM_URL) as response:
        return response.read().decode("utf-8")


def parse_values(source):
    block = source.split(MARKER, 1)[1].split("}", 1)[0]
    values = [int(v) for v in re.findall(r"\d+", block)]
    if len(values) != EXPECTED_COUNT:
        raise SystemExit(f"expected {EXPECTED_COUNT} values, found {len(values)}")
    if values[0] != EXPECTED_MIN or values[-1] != EXPECTED_MAX:
        raise SystemExit(
            f"unexpected range {values[0]}..{values[-1]}, "
            f"expected {EXPECTED_MIN}..{EXPECTED_MAX}"
        )
    if values != sorted(values) or len(set(values)) != len(values):
        raise SystemExit("table is not strictly increasing")
    return values


def render(values):
    base = values[0]
    lines = [
        "// Generated from ummalqura.go in hablullah/go-hijri. Do not edit by hand.",
        "// Regenerate with tools/generate_umm_al_qura_table.py.",
        "#ifndef GOHIJRI_UMMALQURA_DATA_H",
        "#define GOHIJRI_UMMALQURA_DATA_H",
        "",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "",
        "#ifndef PROGMEM",
        "#define PROGMEM",
        "#endif",
        "",
        "namespace gohijri {",
        "namespace detail {",
        "",
        "// Start of each Umm al-Qura lunation as Modified Chronological Julian Day Number.",
        "// Stored as uint16_t offsets from kUmmAlQuraLunationBase to keep the",
        f"// table at about {EXPECTED_COUNT * 2 / 1024:.1f} KB instead of twice that.",
        f"static const int32_t kUmmAlQuraLunationBase = {base};",
        "static const uint16_t kUmmAlQuraLunationOffsets[] PROGMEM = {",
    ]

    for i in range(0, len(values), 10):
        chunk = values[i:i + 10]
        lines.append("    " + ", ".join(f"{v - base}U" for v in chunk) + ",")

    lines.extend(
        [
            "};",
            "",
            "static const size_t kUmmAlQuraLunationCount =",
            "    sizeof(kUmmAlQuraLunationOffsets) / sizeof(kUmmAlQuraLunationOffsets[0]);",
            "",
            "}  // namespace detail",
            "}  // namespace gohijri",
            "",
            "#endif  // GOHIJRI_UMMALQURA_DATA_H",
            "",
        ]
    )
    return "\n".join(lines)


def main():
    default_output = Path(__file__).resolve().parents[1] / "src" / "UmmAlQuraData.h"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="path to ummalqura.go")
    parser.add_argument("--output", type=Path, default=default_output)
    args = parser.parse_args()

    values = parse_values(read_source(args.source))
    args.output.write_text(render(values), encoding="utf-8", newline="\n")
    print(f"wrote {args.output} ({len(values)} entries)")


if __name__ == "__main__":
    main()
