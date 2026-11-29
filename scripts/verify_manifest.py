#!/usr/bin/env python3
"""
Deterministic SHA-256 Repository Manifest Generator & Verifier
==============================================================
Computes per-file SHA-256 digests and a domain-separated tree digest across all
repository files (excluding .git/, build/, __pycache__/, and MANIFEST_SHA256.json).
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import sys
from typing import Dict, List

REPO_ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = REPO_ROOT / "MANIFEST_SHA256.json"


def collect_tracked_hashes() -> Dict[str, str]:
    entries: Dict[str, str] = {}
    for p in sorted(REPO_ROOT.rglob("*")):
        if not p.is_file():
            continue
        rel = p.relative_to(REPO_ROOT)
        if any(part in {".git", "build", "__pycache__", ".pytest_cache"} for part in rel.parts):
            continue
        if p.suffix in {".o", ".vvp", ".pyc"}:
            continue
        rel_str = rel.as_posix()
        if rel_str == "MANIFEST_SHA256.json":
            continue
        digest = hashlib.sha256(p.read_bytes()).hexdigest()
        entries[rel_str] = digest
    return entries


def compute_tree_sha256(entries: Dict[str, str]) -> str:
    h = hashlib.sha256()
    h.update(b"ROSETTA_OMNI_CODEX_TREE_V1\n")
    for rel_path in sorted(entries):
        h.update(f"{entries[rel_path]}  {rel_path}\n".encode("utf-8"))
    return h.hexdigest()


def build_manifest_payload() -> Dict[str, object]:
    entries = collect_tracked_hashes()
    return {
        "schema": "ROSETTA_OMNI_CODEX_MANIFEST_V1",
        "claim_boundary": "L1_DETERMINISTIC_SOFTWARE_AND_RTL_ONLY",
        "file_count": len(entries),
        "tree_sha256": compute_tree_sha256(entries),
        "files": entries,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Write or verify MANIFEST_SHA256.json")
    parser.add_argument("--write", action="store_true", help="Write fresh MANIFEST_SHA256.json")
    args = parser.parse_args()

    live = build_manifest_payload()

    if args.write:
        MANIFEST_PATH.write_text(
            json.dumps(live, indent=2, sort_keys=False) + "\n",
            encoding="utf-8",
        )
        print(
            f"[MANIFEST_SEALED] {live['file_count']} files -> tree_sha256={live['tree_sha256']}"
        )
        return 0

    if not MANIFEST_PATH.is_file():
        print("[MANIFEST_KILL] MANIFEST_SHA256.json missing.", file=sys.stderr)
        return 1

    recorded = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
    if recorded != live:
        rec_files: Dict[str, str] = recorded.get("files", {})
        live_files: Dict[str, str] = live["files"]  # type: ignore[assignment]
        diffs: List[str] = []
        for k in sorted(set(rec_files) | set(live_files)):
            if rec_files.get(k) != live_files.get(k):
                diffs.append(f"  {k}: recorded={rec_files.get(k)} != live={live_files.get(k)}")
        print("[MANIFEST_KILL] SHA-256 drift detected:\n" + "\n".join(diffs), file=sys.stderr)
        return 1

    print(
        f"[MANIFEST_OPEN] {live['file_count']} files verified (tree_sha256={live['tree_sha256'][:16]}...)."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
