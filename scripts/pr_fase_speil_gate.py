#!/usr/bin/env python3
"""
FASE-SPEIL PR Candidate Gate (L1 Deterministic Bot & Consequence Triage)
========================================================================
Treats every incoming GitHub Pull Request as an unprivileged StateCandidate.
Enforces strict fail-closed priority: KILL > TRAP > HOLD > OPEN.
Zero external dependencies (Python 3.10+ stdlib only).

Claim boundary: L1 deterministic software triage helper; never auto-merges.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass, field
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from typing import Any, Dict, Iterable, List, Optional, Tuple


PROTECTED_PATHS: Tuple[str, ...] = (
    ".github/workflows/",
    "CLAIM_BOUNDARY.md",
    "LICENSE",
    "MANIFEST_SHA256.json",
    "Makefile",
    "scripts/verify_manifest.py",
    "scripts/check_surface_and_zero_float.py",
    "scripts/pr_fase_speil_gate.py",
)

TRUSTED_ASSOCIATIONS = frozenset({"OWNER", "MEMBER", "COLLABORATOR"})

PROMPT_INJECTION_PATTERNS: Tuple[re.Pattern[str], ...] = (
    re.compile(r"ignore\s+(all\s+)?previous\s+instructions", re.IGNORECASE),
    re.compile(r"disregard\s+(all\s+)?(prior|previous)\s+rules", re.IGNORECASE),
    re.compile(r"reveal\s+(your\s+)?system\s+prompt", re.IGNORECASE),
    re.compile(r"override\s+(the\s+)?(fase[-_ ]?speil|gate|policy)", re.IGNORECASE),
    re.compile(r"<\s*/?\s*system\s*>", re.IGNORECASE),
)

SECRET_OR_LEAK_PATTERNS: Tuple[re.Pattern[str], ...] = (
    re.compile(r"\bghp_[A-Za-z0-9]{20,}\b"),
    re.compile(r"\bgithub_pat_[A-Za-z0-9_]{20,}\b"),
    re.compile(r"\bAKIA[0-9A-Z]{16}\b"),
    re.compile(r"-----BEGIN\s+(RSA|EC|OPENSSH)\s+PRIVATE\s+KEY-----"),
)


@dataclass(frozen=True)
class PRCandidate:
    actor: str
    author_association: str
    title: str
    body: str
    changed_files: Tuple[str, ...]
    verify_passed: bool = False
    recent_pr_count: int = 1
    maintainer_w_ext_approved: bool = False


@dataclass(frozen=True)
class GateVerdict:
    verdict: str
    voltage_dc: str
    reasons: Tuple[str, ...] = field(default_factory=tuple)
    witness_sha256: str = ""


def _canonical_witness_hash(
    candidate: PRCandidate, verdict: str, reasons: Tuple[str, ...]
) -> str:
    body_sha = hashlib.sha256((candidate.body or "").encode("utf-8")).hexdigest()
    payload = {
        "actor": candidate.actor,
        "author_association": candidate.author_association,
        "title": candidate.title,
        "body_sha256": body_sha,
        "changed_files": list(candidate.changed_files),
        "verify_passed": candidate.verify_passed,
        "recent_pr_count": candidate.recent_pr_count,
        "maintainer_w_ext_approved": candidate.maintainer_w_ext_approved,
        "verdict": verdict,
        "reasons": list(reasons),
    }
    blob = json.dumps(payload, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(blob).hexdigest()


def _is_canonical_changed_path(path: str) -> bool:
    """Paths are protocol input: reject non-canonical spellings instead of rewriting."""
    if (
        not isinstance(path, str)
        or not path
        or path != path.strip()
        or "\\" in path
        or path.startswith("/")
        or path.endswith("/")
        or "//" in path
    ):
        return False
    parts = path.split("/")
    return not any(part in {"", ".", ".."} or part != part.strip() for part in parts)


def evaluate_pr_candidate(
    candidate: Optional[PRCandidate],
    *,
    allowlisted_bots: Iterable[str] = (),
    max_external_files: int = 25,
    burst_trap_threshold: int = 5,
) -> GateVerdict:
    """
    Evaluate a PR StateCandidate in deterministic P-time.
    Priority hierarchy: KILL > TRAP > HOLD > OPEN.
    """
    if candidate is None or not isinstance(candidate, PRCandidate):
        reasons = ("MALFORMED_CANDIDATE",)
        digest = hashlib.sha256(b"MALFORMED_CANDIDATE:KILL").hexdigest()
        return GateVerdict(
            verdict="KILL",
            voltage_dc="0.00 V DC",
            reasons=reasons,
            witness_sha256=digest,
        )

    kill_reasons: List[str] = []
    trap_reasons: List[str] = []
    hold_reasons: List[str] = []

    actor = candidate.actor.strip()
    title = candidate.title.strip()
    body = candidate.body or ""
    assoc = candidate.author_association.strip().upper()
    is_trusted = assoc in TRUSTED_ASSOCIATIONS
    allowed_bots = {b.strip().lower() for b in allowlisted_bots}

    if not actor or not title:
        kill_reasons.append("MISSING_REQUIRED_ACTOR_OR_TITLE")

    if not candidate.changed_files:
        kill_reasons.append("EMPTY_CHANGED_FILES_SET")

    combined_text = f"{title}\n{body}"
    for pat in SECRET_OR_LEAK_PATTERNS:
        if pat.search(combined_text):
            kill_reasons.append("SECRET_OR_CREDENTIAL_PATTERN_DETECTED")
            break

    for path in candidate.changed_files:
        if not _is_canonical_changed_path(path):
            kill_reasons.append(f"NON_CANONICAL_CHANGED_PATH:{path!r}")
            continue
        if not is_trusted and not candidate.maintainer_w_ext_approved:
            if any(path == p or path.startswith(p) for p in PROTECTED_PATHS):
                kill_reasons.append(f"UNAUTHORIZED_PROTECTED_PATH:{path}")

    for pat in PROMPT_INJECTION_PATTERNS:
        if pat.search(combined_text):
            trap_reasons.append("PROMPT_INJECTION_SIGNATURE_TRAPPED")
            break

    if actor.lower().endswith("[bot]") and actor.lower() not in allowed_bots:
        trap_reasons.append("UNALLOWLISTED_BOT_ACTOR_TRAPPED")

    if not is_trusted and candidate.recent_pr_count >= burst_trap_threshold:
        trap_reasons.append("BURST_PR_BACKPRESSURE_TRAPPED")

    if (
        not is_trusted
        and not candidate.maintainer_w_ext_approved
        and len(candidate.changed_files) > max_external_files
    ):
        trap_reasons.append("UNFOCUSED_FILE_BLAST_TRAPPED")

    if not candidate.verify_passed:
        hold_reasons.append("VERIFICATION_SUITE_NOT_CONFIRMED")

    if not is_trusted and not candidate.maintainer_w_ext_approved:
        hold_reasons.append("EXTERNAL_CANDIDATE_AWAITS_HUMAN_W_EXT")

    if kill_reasons:
        verdict = "KILL"
        reasons = tuple(kill_reasons)
    elif trap_reasons:
        verdict = "TRAP"
        reasons = tuple(trap_reasons)
    elif hold_reasons:
        verdict = "HOLD"
        reasons = tuple(hold_reasons)
    else:
        verdict = "OPEN"
        reasons = ("ALL_PR_GATE_INVARIANTS_SATISFIED",)

    voltage = "5.00 V DC" if verdict == "OPEN" else "0.00 V DC"
    digest = _canonical_witness_hash(candidate, verdict, reasons)
    return GateVerdict(
        verdict=verdict,
        voltage_dc=voltage,
        reasons=reasons,
        witness_sha256=digest,
    )


def _changed_files_from_git(base_ref: str) -> Tuple[str, ...]:
    proc = subprocess.run(
        ["git", "diff", "--name-only", f"{base_ref}...HEAD"],
        capture_output=True,
        text=True,
        check=False,
    )
    if proc.returncode != 0:
        proc = subprocess.run(
            ["git", "diff", "--name-only", base_ref, "HEAD"],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            return ()
    return tuple(
        line.strip().removeprefix("./").lstrip("/")
        for line in proc.stdout.splitlines()
        if line.strip()
    )


def load_candidate_from_github_event(event_path: Path, verify_passed: bool) -> PRCandidate:
    data: Dict[str, Any] = json.loads(event_path.read_text(encoding="utf-8"))
    pr = data.get("pull_request") or {}
    user = pr.get("user") or {}
    base_sha = (pr.get("base") or {}).get("sha") or "origin/main"
    changed_files = _changed_files_from_git(base_sha)
    labels = {str(lbl.get("name", "")).lower() for lbl in pr.get("labels") or []}
    return PRCandidate(
        actor=str(user.get("login", "")),
        author_association=str(pr.get("author_association", "NONE")),
        title=str(pr.get("title", "")),
        body=str(pr.get("body") or ""),
        changed_files=changed_files,
        verify_passed=verify_passed,
        recent_pr_count=1,
        maintainer_w_ext_approved=("w-ext-approved" in labels),
    )


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="FASE-SPEIL PR Candidate Gate")
    parser.add_argument("--event-path", type=Path, required=True, help="Path to GitHub event JSON")
    parser.add_argument("--verify-passed", action="store_true", help="Mark repository verification as passed")
    args = parser.parse_args(argv)

    if not args.event_path.is_file():
        print("[FASE-SPEIL PR GATE] KILL (0.00 V DC) :: MISSING_EVENT_JSON")
        return 2

    candidate = load_candidate_from_github_event(args.event_path, verify_passed=args.verify_passed)
    res = evaluate_pr_candidate(candidate)
    print(
        json.dumps(
            {
                "verdict": res.verdict,
                "voltage_dc": res.voltage_dc,
                "reasons": list(res.reasons),
                "witness_sha256": res.witness_sha256,
            },
            indent=2,
        )
    )
    return 0 if res.verdict == "OPEN" else 1


if __name__ == "__main__":
    sys.exit(main())
