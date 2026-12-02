#!/usr/bin/env python3
"""Compare RIXE's Unreal asset manifest with a pristine Unreal 5.8 template project.

The comparison is evidentiary only. It never changes the manifest or grants a licence.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from collections import Counter, defaultdict
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
VALID_EXTENSIONS = {".uasset", ".umap"}


def load_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise SystemExit(f"FAILED: cannot read JSON {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise SystemExit(f"FAILED: JSON root must be an object: {path}")
    return value


def git_blob_sha1(path: Path) -> str:
    """Return the SHA-1 used by Git for an ordinary blob, including its header."""
    try:
        data = path.read_bytes()
    except OSError as exc:
        raise SystemExit(f"FAILED: cannot read asset {path}: {exc}") from exc
    header = f"blob {len(data)}\0".encode("ascii")
    return hashlib.sha1(header + data).hexdigest()


def safe_content_relative_path(manifest_path: str) -> Path:
    posix = PurePosixPath(manifest_path)
    if posix.is_absolute() or ".." in posix.parts or not posix.parts:
        raise SystemExit(f"FAILED: unsafe manifest path: {manifest_path}")
    if posix.parts[0] != "Content" or len(posix.parts) < 2:
        raise SystemExit(f"FAILED: expected a Content/ path in manifest: {manifest_path}")
    return Path(*posix.parts[1:])


def discover_reference_assets(content_dir: Path) -> tuple[dict[str, str], dict[str, list[str]]]:
    by_path: dict[str, str] = {}
    by_hash: dict[str, list[str]] = defaultdict(list)
    if not content_dir.is_dir():
        raise SystemExit(f"FAILED: reference Content directory does not exist: {content_dir}")

    for asset in sorted(content_dir.rglob("*")):
        if not asset.is_file() or asset.suffix.lower() not in VALID_EXTENSIONS:
            continue
        relative = asset.relative_to(content_dir).as_posix()
        digest = git_blob_sha1(asset)
        by_path[relative] = digest
        by_hash[digest].append(relative)
    return by_path, dict(by_hash)


def build_report(
    manifest: dict[str, Any],
    reference_content: Path,
    reference_engine_version: str,
    reference_template: str,
) -> dict[str, Any]:
    entries = manifest.get("assets")
    if not isinstance(entries, list):
        raise SystemExit("FAILED: manifest field 'assets' must be a list")

    by_path, by_hash = discover_reference_assets(reference_content)
    results: list[dict[str, Any]] = []
    statuses: Counter[str] = Counter()
    classes: Counter[str] = Counter()
    bytes_total = 0

    for entry in entries:
        if not isinstance(entry, dict):
            raise SystemExit("FAILED: manifest contains a non-object asset entry")
        repo_path = entry.get("path")
        expected_hash = entry.get("git_blob_sha")
        if not isinstance(repo_path, str) or not isinstance(expected_hash, str):
            raise SystemExit("FAILED: manifest entry is missing path or git_blob_sha")

        relative = safe_content_relative_path(repo_path)
        actual_hash = by_path.get(relative.as_posix())
        source_class = str(entry.get("source_classification", "UNDETERMINED"))
        classes[source_class] += 1
        bytes_total += int(entry.get("bytes", 0))

        if actual_hash == expected_hash:
            status = "EXACT_PATH_AND_BINARY_MATCH"
            matching_paths = [relative.as_posix()]
        elif expected_hash in by_hash:
            status = "EXACT_BINARY_MATCH_DIFFERENT_PATH"
            matching_paths = sorted(by_hash[expected_hash])
        elif actual_hash is not None:
            status = "SAME_PATH_DIFFERENT_BINARY"
            matching_paths = []
        else:
            status = "NO_MATCH_FOUND"
            matching_paths = []

        statuses[status] += 1
        results.append({
            "path": repo_path,
            "source_classification": source_class,
            "bytes_in_repository": entry.get("bytes"),
            "git_blob_sha1_in_repository": expected_hash,
            "comparison_status": status,
            "matching_reference_paths": matching_paths,
            "current_license_status": entry.get("license"),
            "current_redistribution_status": entry.get("redistribution"),
            "note": (
                "Exact byte match to the supplied reference Content folder."
                if status in {"EXACT_PATH_AND_BINARY_MATCH", "EXACT_BINARY_MATCH_DIFFERENT_PATH"}
                else (
                    "The same path exists but the binary differs; this can result from modification, "
                    "resaving, version drift, or project-specific serialization. This result is inconclusive."
                    if status == "SAME_PATH_DIFFERENT_BINARY"
                    else (
                        "No same-path or exact-binary match was found. This does not prove a third-party origin."
                    )
                )
            ),
        })

    if manifest.get("asset_count") != len(entries):
        raise SystemExit("FAILED: manifest asset_count does not match the entries list")

    return {
        "schema_version": 1,
        "purpose": "evidence-only comparison; no licence clearance or manifest changes",
        "repository": "zallyx62/FRAYSHIFT",
        "manifest_path": "ASSET_PROVENANCE_MANIFEST.json",
        "reference_engine_version": reference_engine_version,
        "reference_template": reference_template,
        "reference_content_directory": str(reference_content.resolve()),
        "manifest_asset_count": len(entries),
        "manifest_bytes_total": bytes_total,
        "comparison_status_counts": dict(sorted(statuses.items())),
        "source_classification_counts": dict(sorted(classes.items())),
        "assets": results,
        "interpretation": [
            "An exact Git-blob SHA-1 match proves byte-for-byte identity with a file in the supplied reference project.",
            "A same-path/different-binary result is inconclusive: the project may have modified or resaved the asset.",
            "No match is inconclusive and does not prove that the asset is third-party.",
            "External Actors and External Objects may contain project-specific identifiers and references; inspect them and their owning maps in Unreal Editor.",
            "Do not change license or redistribution fields based only on this report."
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--reference-content",
        required=True,
        type=Path,
        help="Content folder from a pristine project created with the same installed Unreal Engine 5.8 template and variant.",
    )
    parser.add_argument(
        "--manifest",
        type=Path,
        default=ROOT / "ASSET_PROVENANCE_MANIFEST.json",
        help="RIXE manifest JSON (default: repository root).",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=ROOT / "ASSET_PROVENANCE_COMPARISON.json",
        help="Local comparison report (default: ignored file in repository root).",
    )
    parser.add_argument("--reference-engine-version", default="5.8")
    parser.add_argument("--reference-template", default="First Person / Arena Shooter")
    parser.add_argument(
        "--overwrite",
        action="store_true",
        help="Allow replacing an existing output report.",
    )
    args = parser.parse_args()

    reference_content = args.reference_content.expanduser().resolve()
    output = args.output.expanduser().resolve()
    if output.exists() and not args.overwrite:
        raise SystemExit(f"FAILED: output already exists; choose another path or pass --overwrite: {output}")

    manifest = load_json(args.manifest.resolve())
    report = build_report(
        manifest,
        reference_content,
        args.reference_engine_version,
        args.reference_template,
    )
    output.parent.mkdir(parents=True, exist_ok=True)
    try:
        output.write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
            newline="\n",
        )
    except OSError as exc:
        raise SystemExit(f"FAILED: cannot write comparison report {output}: {exc}") from exc

    print(f"OK: compared {report['manifest_asset_count']} manifest assets.")
    for status, count in report["comparison_status_counts"].items():
        print(f"  {status}: {count}")
    print(f"Report: {output}")
    print("No licence or redistribution status was changed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
