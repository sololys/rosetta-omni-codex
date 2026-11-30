#!/usr/bin/env python3
"""
Surface Hygiene, Zero-Leak, Zero-Float AST/Token/Opcode, & MathJax Verifier
===========================================================================
Enforces across rosetta-omni-codex:
  1. Zero private monorepo or host-path leaks across all repository files.
  2. Zero floating-point tokens in C11, SystemVerilog RTL, and Python kernel files.
  3. Zero Python AST float literals or float() calls across all Python files.
  4. Zero x86_64 SSE/AVX/x87 FPU registers in compiled C11 object disassembly.
  5. Zero GitHub cmark-gfm MathJax collisions ($...$- or $...$[A-Za-z0-9]) in Markdown.
  6. Zero tab characters or trailing whitespace inside ```text ASCII plates.
"""

from __future__ import annotations

import argparse
import ast
from pathlib import Path
import re
import subprocess
import sys
from typing import List, Tuple

REPO_ROOT = Path(__file__).resolve().parents[1]
SELF_REL = "scripts/check_surface_and_zero_float.py"

# Assembled via concatenation so this guard file never contains literal leak strings
FORBIDDEN_FRAGMENTS: Tuple[str, ...] = (
    "/" + "home/" + "sololyset",
    "Gemini" + "-" + "Core",
    "00_" + "INTERKOGNITIV",
    "00_" + "KANONISK_KJERNE",
    "03_" + "ENGINES",
    "04_" + "REALITY_FORGE",
    "05_" + "PATENTS",
    "07_" + "BOKHYLLA",
    "09_" + "SYSTEM",
    "CAR" + "BON/",
)

FP_TOKEN_RE = re.compile(r"(?<![A-Za-z0-9_])(" + "flo" + "at|" + "dou" + "ble|" + "flo" + "at32|" + "flo" + "at64)(?![A-Za-z0-9_])")
FPU_ASM_RE = re.compile(r"%(xmm|ymm|zmm)\d+|%st\(|cvtsi2s[sd]|adds[sd]|subs[sd]|muls[sd]|divs[sd]")

ZERO_FP_TOKEN_DIRS = ("include", "src", "rtl", "engines")


def iter_repo_files() -> List[Path]:
    out: List[Path] = []
    for p in sorted(REPO_ROOT.rglob("*")):
        if not p.is_file():
            continue
        rel_parts = p.relative_to(REPO_ROOT).parts
        if any(part in {".git", "build", "__pycache__", ".pytest_cache"} for part in rel_parts):
            continue
        if p.suffix in {".o", ".vvp", ".pyc"}:
            continue
        out.append(p)
    return out


def check_leaks(files: List[Path]) -> List[str]:
    errors: List[str] = []
    for p in files:
        rel = p.relative_to(REPO_ROOT).as_posix()
        if rel == SELF_REL:
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        for frag in FORBIDDEN_FRAGMENTS:
            if frag in text:
                errors.append(f"LEAK:{rel}: contains forbidden fragment {frag!r}")
    return errors


def check_fp_tokens_and_ast(files: List[Path]) -> List[str]:
    errors: List[str] = []
    for p in files:
        rel = p.relative_to(REPO_ROOT).as_posix()
        text = p.read_text(encoding="utf-8", errors="ignore")

        if rel.split("/", 1)[0] in ZERO_FP_TOKEN_DIRS or rel in {
            "tests/test_rosetta_omni_c11.c",
            "tests/test_rosetta_omni_python.py",
            "tests/test_c11_rtl_python_parity.py",
            "tests/test_hw_primitives_parity.py",
            "tests/test_doc78_sluice_parity.py",
            "tests/test_irei_sluice_parity.py",
        }:
            for m in FP_TOKEN_RE.finditer(text):
                line_no = text.count("\n", 0, m.start()) + 1
                errors.append(f"FP_TOKEN:{rel}:{line_no}: forbidden token {m.group(0)!r}")

        if p.suffix == ".py":
            tree = ast.parse(text, filename=rel)
            for node in ast.walk(tree):
                if isinstance(node, ast.Constant) and type(node.value).__name__ == ("flo" + "at"):
                    errors.append(f"AST_FP_LITERAL:{rel}:{getattr(node, 'lineno', 0)}")
                if isinstance(node, ast.Name) and node.id == ("flo" + "at"):
                    errors.append(f"AST_FP_CALL:{rel}:{getattr(node, 'lineno', 0)}")
    return errors


def check_markdown_mathjax_and_plates(files: List[Path]) -> List[str]:
    errors: List[str] = []
    inline_math_span = re.compile(r"(?<!\$)\$(?!\$)([^$\n]+?)\$(?!\$)")
    collision_chars = set("-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")

    for p in files:
        if p.suffix != ".md":
            continue
        rel = p.relative_to(REPO_ROOT).as_posix()
        lines = p.read_text(encoding="utf-8").splitlines()
        in_code = False
        in_text_plate = False
        plate_box_width: int | None = None

        for idx, line in enumerate(lines, start=1):
            stripped = line.strip()
            if stripped.startswith("```"):
                if not in_code:
                    in_code = True
                    in_text_plate = stripped == "```text"
                    plate_box_width = None
                else:
                    in_code = False
                    in_text_plate = False
                    plate_box_width = None
                continue

            if in_text_plate:
                if "\t" in line:
                    errors.append(f"PLATE_TAB:{rel}:{idx}: tab inside ```text plate")
                if line != line.rstrip(" "):
                    errors.append(f"PLATE_TRAILING_SPACE:{rel}:{idx}: trailing space inside ```text plate")
                if (line.startswith("+") and line.endswith("+")) or (
                    line.startswith("|") and line.endswith("|")
                ):
                    if plate_box_width is None:
                        plate_box_width = len(line)
                    elif len(line) != plate_box_width:
                        errors.append(
                            f"PLATE_RAGGED_BORDER:{rel}:{idx}: len={len(line)} != {plate_box_width}"
                        )
            elif not in_code:
                # Strip inline backticks before checking $...$ collisions
                scrubbed = re.sub(r"`[^`]*`", "", line)
                # Remove display $$...$$ blocks on single lines before inline check
                scrubbed = re.sub(r"\$\$[^$]+\$\$", " ", scrubbed)
                for m in inline_math_span.finditer(scrubbed):
                    end_pos = m.end()
                    if end_pos < len(scrubbed) and scrubbed[end_pos] in collision_chars:
                        errors.append(
                            f"MATHJAX_COLLISION:{rel}:{idx}: closing $ followed immediately by "
                            f"{scrubbed[end_pos]!r} after {m.group(0)!r}"
                        )
    return errors


def check_c11_object_disassembly(obj_paths: List[Path]) -> List[str]:
    errors: List[str] = []
    for obj in obj_paths:
        if not obj.is_file():
            errors.append(f"MISSING_OBJ:{obj}")
            continue
        proc = subprocess.run(
            ["objdump", "-d", str(obj)],
            capture_output=True,
            text=True,
            check=True,
        )
        for idx, line in enumerate(proc.stdout.splitlines(), start=1):
            if FPU_ASM_RE.search(line):
                errors.append(f"FPU_OPCODE:{obj.name}:{idx}: {line.strip()}")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify zero leaks, zero FP, and surface discipline.")
    parser.add_argument(
        "--obj",
        action="append",
        default=[],
        help="Compiled .o file to inspect with objdump -d for zero FPU instructions.",
    )
    args = parser.parse_args()

    files = iter_repo_files()
    errors: List[str] = []
    errors.extend(check_leaks(files))
    errors.extend(check_fp_tokens_and_ast(files))
    errors.extend(check_markdown_mathjax_and_plates(files))
    if args.obj:
        errors.extend(check_c11_object_disassembly([Path(x) for x in args.obj]))

    if errors:
        for err in errors:
            print(f"[SURFACE_KILL] {err}", file=sys.stderr)
        return 1

    print(
        f"[SURFACE_OPEN] {len(files)} files verified: 0 leaks, 0 FP tokens/AST, "
        f"0 MathJax collisions, {len(args.obj)} object files FPU-free."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
