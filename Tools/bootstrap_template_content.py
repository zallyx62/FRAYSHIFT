#!/usr/bin/env python3
"""Recreate Epic template content from a legitimate local Unreal Engine install.

Step 5 of PRIORITY_LICENCE_RESOLUTION_2026-11-29.md.

Epic template content is NOT redistributed by this repository's licences. A
source clone must obtain it from the developer's own UE install (Templates /
Samples folders), under Epic's EULA. This script:

  * mirrors the layout the UE 5.8 project wizard produces for the First Person
    Blueprint template with the Arena Shooter variant (TP_FirstPersonBP plus its
    shared content packs, see TEMPLATE_LAYOUT; verified on 1 Dec 2026 against
    a local UE 5.8 install: 333 repository files byte-identical);
  * --assemble-reference DIR writes that pristine layout to DIR so
    Tools/audit_template_provenance.py can compare against it;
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


def committable(rels: list[str]) -> list[str]:
    """Return the Content-relative paths that Git would offer to commit (untracked, not ignored)."""
    if not rels:
        return []
    import subprocess
    try:
        out = subprocess.run(
            ["git", "-C", str(REPO_ROOT), "ls-files", "--others", "--exclude-standard", "-z", "--", "Content"],
            capture_output=True, check=True,
        ).stdout.decode("utf-8", "replace")
    except (OSError, subprocess.CalledProcessError):
        return []
    untracked = {p[len("Content/"):] for p in out.split("\0") if p.startswith("Content/")}
    return sorted(r.replace("\\", "/") for r in rels if r.replace("\\", "/") in untracked)


def git_blob_sha1(path: Path) -> str:
    data = path.read_bytes()
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


# (source folder relative to the UE root, destination relative to Content/).
# Taken from Templates/TP_FirstPersonBP/Config/TemplateDefs.ini (SharedContentPacks
# and the ArenaShooter variant) of UE 5.8.
TEMPLATE_LAYOUT = [
    ("Templates/TP_FirstPersonBP/Content", ""),
    ("Templates/TemplateResources/High/Characters/Content", "Characters"),
    ("Templates/TemplateResources/High/LevelPrototyping/Content", "LevelPrototyping"),
    ("Templates/TemplateResources/High/Input/Content", "Input"),
    ("Templates/TemplateResources/Standard/Weapons/Content", "Weapons"),
    ("Templates/TemplateResources/Standard/Variant_Shooter/Content", "Variant_Shooter"),
    ("Templates/TemplateResources/Standard/Variant_Shooter/__ExternalActors__", "__ExternalActors__/Variant_Shooter"),
    ("Templates/TemplateResources/Standard/Variant_Shooter/__ExternalObjects__", "__ExternalObjects__/Variant_Shooter"),
]
PACKAGE_SUFFIXES = {".uasset", ".umap"}


def template_files(ue_root: Path) -> list[tuple[Path, Path]]:
    """Return (source file, path relative to Content/) for every template package."""
    files = []
    for src_rel, dst_rel in TEMPLATE_LAYOUT:
        base = ue_root / src_rel
        if not base.is_dir():
            raise SystemExit(f"FAILED: expected UE 5.8 template folder is missing: {base}")
        for src in sorted(p for p in base.rglob("*") if p.is_file() and p.suffix.lower() in PACKAGE_SUFFIXES):
            files.append((src, Path(dst_rel) / src.relative_to(base)))
    return files


def find_ue_root(explicit: str | None) -> Path | None:
    roots = [explicit] if explicit else [h for h in UE_ROOT_HINTS if h]
    for root in roots:
        if (Path(root) / TEMPLATE_LAYOUT[0][0]).is_dir():
            return Path(root)
    return None


def compare(files: list[tuple[Path, Path]]):
    missing, identical, different = [], [], []
    for src, rel in files:
        dst = CONTENT / rel
        if not dst.exists():
            missing.append((src, rel))
        elif git_blob_sha1(src) == git_blob_sha1(dst):
            identical.append(rel)
        else:
            different.append(rel)
    return missing, identical, different


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ue-root", help="Local UE install root (or set UE_ROOT)")
    ap.add_argument("--template-content", help="Single pristine Content folder, bypasses the UE layout")
    ap.add_argument("--assemble-reference", metavar="DIR",
                    help="Write the pristine template layout to DIR/Content for the provenance audit, then exit")
    ap.add_argument("--apply", action="store_true", help="Copy missing files (never overwrites)")
    args = ap.parse_args()

    if args.template_content:
        tc = Path(args.template_content)
        if not tc.is_dir():
            print(f"Not a folder: {tc}", file=sys.stderr)
            return 1
        files = [(p, p.relative_to(tc)) for p in sorted(tc.rglob("*"))
                 if p.is_file() and p.suffix.lower() in PACKAGE_SUFFIXES]
        source = str(tc)
    else:
        ue_root = find_ue_root(args.ue_root)
        if ue_root is None:
            print("UE 5.8 install not found. Pass --ue-root or set UE_ROOT.", file=sys.stderr)
            return 1
        files = template_files(ue_root)
        source = f"{ue_root} (First Person BP + Arena Shooter layout)"

    if args.assemble_reference:
        out = Path(args.assemble_reference) / "Content"
        if out.exists() and any(out.iterdir()):
            print(f"Refusing to write into a non-empty folder: {out}", file=sys.stderr)
            return 1
        for src, rel in files:
            (out / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, out / rel)
        print(f"Assembled {len(files)} pristine template packages in {out}")
        return 0

    if args.apply:
        for fab in FAB_DIRS:
            fab.mkdir(parents=True, exist_ok=True)

    missing, identical, different = compare(files)
    print(source)
    print(f"  missing: {len(missing)}  identical: {len(identical)}  different: {len(different)}")
    if different:
        print("  Different files are left untouched; review them with audit_template_provenance.py.")
    if args.apply:
        for src, rel in missing:
            dst = CONTENT / rel
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
        print(f"  copied {len(missing)} missing files (nothing overwritten)")
        exposed = committable([rel for _, rel in missing])
        if exposed:
            print(f"  WARNING: {len(exposed)} copied Epic files are neither tracked nor Git-ignored;"
                  " do not commit them (Epic content is not covered by the RIXE licences):", file=sys.stderr)
            for rel in exposed[:20]:
                print(f"    Content/{rel}", file=sys.stderr)
            if len(exposed) > 20:
                print(f"    ... and {len(exposed) - 20} more", file=sys.stderr)
    else:
        print("  dry run: nothing copied (use --apply)")
    print("Fab: download free Fab Standard / CC BY items manually into FabPrivate/ (see FAB_UNREAL_LICENSE_DECISION_2026-11-28.md).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
