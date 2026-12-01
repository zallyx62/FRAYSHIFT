#!/usr/bin/env python3
"""Recreate Epic template content from a legitimate local Unreal Engine install.

Step 5 of PRIORITY_LICENCE_RESOLUTION_2026-11-29.md.

Epic template content is NOT redistributed by this repository's licences. A
source clone must obtain it from the developer's own UE install (Templates /
Samples folders), under Epic's EULA. This script:

  * locates candidate template Content folders in a local UE install
    (the exact 5.8 folder layout is NOT verified: use --template-content to
    point at the right folder if auto-detection finds nothing);
  * compares each template file with the repository's Content by Git blob
    SHA-1 (same method as Tools/audit_template_provenance.py);
  * in --apply mode, copies only files that are MISSING from Content/.
    It never overwrites or deletes anything;
  * creates the Git-ignored FabPrivate/ folders used for free Fab Standard items.

Fab Standard assets must be downloaded manually from Fab (free listings only,
Fab Standard or CC BY; never buy or sell). See FAB_UNREAL_LICENSE_DECISION_2026-11-28.md.

This is not legal advice and does not prove provenance. Run
Tools/audit_template_provenance.py for the provenance evidence.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
CONTENT = REPO_ROOT / "Content"
FAB_DIRS = [REPO_ROOT / "FabPrivate", CONTENT / "FabPrivate"]
UE_ROOT_HINTS = [
    os.environ.get("UE_ROOT", ""),
    r"C:\Program Files\Epic Games\UE_5.8",
    "/Users/Shared/Epic Games/UE_5.8",
    str(Path.home() / "UnrealEngine"),
]


def git_blob_sha1(path: Path) -> str:
    data = path.read_bytes()
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def find_template_contents(ue_root: Path) -> list[Path]:
    found = []
    for base in (ue_root / "Templates", ue_root / "Samples"):
        if not base.is_dir():
            continue
        for content in base.glob("*/Content"):
            if (content / "FirstPerson").is_dir() or (content / "Variant_Shooter").is_dir():
                found.append(content)
    return found


def compare(template_content: Path):
    missing, identical, different = [], [], []
    for src in sorted(p for p in template_content.rglob("*") if p.is_file()):
        rel = src.relative_to(template_content)
        dst = CONTENT / rel
        if not dst.exists():
            missing.append(rel)
        elif git_blob_sha1(src) == git_blob_sha1(dst):
            identical.append(rel)
        else:
            different.append(rel)
    return missing, identical, different


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ue-root", help="Local UE install root (or set UE_ROOT)")
    ap.add_argument("--template-content", help="Template Content folder, bypasses auto-detection")
    ap.add_argument("--apply", action="store_true", help="Copy missing files (never overwrites)")
    args = ap.parse_args()

    if args.template_content:
        candidates = [Path(args.template_content)]
    else:
        roots = [Path(args.ue_root)] if args.ue_root else [Path(h) for h in UE_ROOT_HINTS if h]
        candidates = [c for r in roots if r.is_dir() for c in find_template_contents(r)]
    candidates = [c for c in candidates if c.is_dir()]
    if not candidates:
        print("No template Content folder found. Pass --template-content or --ue-root.", file=sys.stderr)
        return 1

    for fab in FAB_DIRS:
        if args.apply:
            fab.mkdir(parents=True, exist_ok=True)

    for tc in candidates:
        missing, identical, different = compare(tc)
        print(f"{tc}\n  missing: {len(missing)}  identical: {len(identical)}  different: {len(different)}")
        if different:
            print("  Different files are left untouched; review them with audit_template_provenance.py.")
        if args.apply:
            for rel in missing:
                dst = CONTENT / rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(tc / rel, dst)
            print(f"  copied {len(missing)} missing files (nothing overwritten)")
        else:
            print("  dry run: nothing copied (use --apply)")
    print("Fab: download free Fab Standard / CC BY items manually into FabPrivate/ (see FAB_UNREAL_LICENSE_DECISION_2026-11-28.md).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
