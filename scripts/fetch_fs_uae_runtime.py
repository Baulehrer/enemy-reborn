#!/usr/bin/env python3
"""Fetch and verify the pinned portable FS-UAE runtime for packaging."""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
INPUTS = ROOT / "packaging" / "release-inputs.json"


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def safe_extract_tar(bundle: tarfile.TarFile, output: Path) -> None:
    """Extract without path traversal, including on Python 3.10 runners."""
    output_root = output.resolve()
    for member in bundle.getmembers():
        destination = (output / member.name).resolve()
        if not destination.is_relative_to(output_root):
            raise SystemExit(f"Unsafe archive member: {member.name}")
        if member.issym() or member.islnk():
            link_target = (destination.parent / member.linkname).resolve()
            if not link_target.is_relative_to(output_root):
                raise SystemExit(f"Unsafe archive link: {member.name}")
    bundle.extractall(output)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--platform",
        required=True,
        choices=("linux_x64", "windows_x64", "macos_x64", "macos_arm64"),
    )
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    config = json.loads(INPUTS.read_text(encoding="utf-8"))["fs_uae"]
    artifact = config[args.platform]
    args.output.mkdir(parents=True, exist_ok=True)

    suffix = ".zip" if artifact["url"].endswith(".zip") else ".tar.xz"
    with tempfile.TemporaryDirectory(prefix="enemy-fs-uae-") as temporary:
        archive = Path(temporary) / f"fs-uae{suffix}"
        with urllib.request.urlopen(artifact["url"], timeout=120) as response:
            with archive.open("wb") as target:
                shutil.copyfileobj(response, target)
        actual = sha256(archive)
        if actual != artifact["sha256"]:
            raise SystemExit(
                f"FS-UAE archive hash mismatch: {actual} != {artifact['sha256']}"
            )
        if suffix == ".zip":
            with zipfile.ZipFile(archive) as bundle:
                bundle.extractall(args.output)
        else:
            with tarfile.open(archive) as bundle:
                safe_extract_tar(bundle, args.output)

    executable = args.output / artifact["executable"]
    if not executable.is_file():
        raise SystemExit(f"Pinned FS-UAE executable is missing: {executable}")
    if args.platform != "windows_x64":
        executable.chmod(executable.stat().st_mode | 0o111)
    print(args.output.resolve())


if __name__ == "__main__":
    main()
