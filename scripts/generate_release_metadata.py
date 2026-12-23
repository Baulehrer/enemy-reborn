#!/usr/bin/env python3
"""Generate release provenance and a compact SPDX 2.3 SBOM."""

from __future__ import annotations

import argparse
import datetime as dt
import hashlib
import json
import os
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def git_value(*args: str) -> str:
    return subprocess.check_output(
        ["git", *args], cwd=ROOT, text=True, stderr=subprocess.DEVNULL
    ).strip()


def selected_files(stage: Path) -> list[dict[str, str | int]]:
    patterns = (
        "assets/adf/*.adf",
        "assets/manual/*.pdf",
        "launcher/data/flutter_assets/assets/video/*.mp4",
        "roms/aros/*.bin",
        "work/kickstart-deps/patches/cli-splash/*.adf",
        "bin/fs-uae/BUNDLE_INFO.txt",
    )
    files: list[dict[str, str | int]] = []
    for pattern in patterns:
        for path in sorted(stage.glob(pattern)):
            if path.is_file():
                files.append(
                    {
                        "path": path.relative_to(stage).as_posix(),
                        "sha256": sha256(path),
                        "size": path.stat().st_size,
                    }
                )
    return files


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("stage", type=Path)
    parser.add_argument("--platform", required=True)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()
    stage = args.stage.resolve()
    if not stage.is_dir():
        raise SystemExit(f"Package stage not found: {stage}")

    commit = os.environ.get("GITHUB_SHA") or git_value("rev-parse", "HEAD")
    source_epoch = int(
        os.environ.get("SOURCE_DATE_EPOCH")
        or git_value("show", "-s", "--format=%ct", "HEAD")
    )
    created = dt.datetime.fromtimestamp(source_epoch, dt.timezone.utc).isoformat().replace(
        "+00:00", "Z"
    )
    inputs_path = ROOT / "packaging" / "release-inputs.json"
    inputs = json.loads(inputs_path.read_text(encoding="utf-8"))
    files = selected_files(stage)

    manifest = {
        "schema_version": 1,
        "product": "Enemy: Tempest Reborn",
        "version": args.version.removeprefix("v"),
        "source_commit": commit,
        "source_date_epoch": source_epoch,
        "platform": args.platform,
        "architecture": "x86_64",
        "fs_uae": inputs["fs_uae"],
        "tracked_payloads": files,
    }
    (stage / "release-manifest.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )

    namespace = (
        "https://github.com/Baulehrer/Enemy-Tempest-Reborn/"
        f"spdx/{args.version.removeprefix('v')}/{args.platform}/{commit}"
    )
    packages = [
        {
            "SPDXID": "SPDXRef-Package-Reborn",
            "name": "Enemy-Tempest-Reborn",
            "versionInfo": args.version.removeprefix("v"),
            "downloadLocation": "NOASSERTION",
            "filesAnalyzed": False,
            "licenseConcluded": "NOASSERTION",
            "licenseDeclared": "LicenseRef-Enemy-Permission",
            "copyrightText": "Copyright 2026 Stephan Kaufmann and respective Enemy rights holders",
        },
        {
            "SPDXID": "SPDXRef-Package-FSUAE",
            "name": "FS-UAE",
            "versionInfo": inputs["fs_uae"]["version"],
            "downloadLocation": inputs["fs_uae"]["source"]["url"],
            "checksums": [
                {
                    "algorithm": "SHA256",
                    "checksumValue": inputs["fs_uae"]["source"]["sha256"],
                }
            ],
            "filesAnalyzed": False,
            "licenseConcluded": "GPL-2.0-only",
            "licenseDeclared": "GPL-2.0-only",
            "copyrightText": "Copyright Frode Solheim and FS-UAE contributors",
        },
        {
            "SPDXID": "SPDXRef-Package-AROS",
            "name": "AROS-amiga-m68k-ROM",
            "versionInfo": "f8e1bic2e-20260621",
            "downloadLocation": "https://github.com/aros-development-team/AROS",
            "filesAnalyzed": False,
            "licenseConcluded": "LicenseRef-AROS-Public-License",
            "licenseDeclared": "LicenseRef-AROS-Public-License",
            "copyrightText": "Copyright AROS Development Team and contributors",
        },
        {
            "SPDXID": "SPDXRef-Package-media-kit",
            "name": "media_kit Flutter packages",
            "versionInfo": "see launcher/flutter_assets/NOTICES.Z",
            "downloadLocation": "https://github.com/media-kit/media-kit",
            "filesAnalyzed": False,
            "licenseConcluded": "MIT",
            "licenseDeclared": "MIT",
            "copyrightText": "Copyright media_kit contributors",
        },
        {
            "SPDXID": "SPDXRef-Package-OpenSans",
            "name": "Open Sans",
            "versionInfo": "3.003",
            "downloadLocation": "https://github.com/googlefonts/opensans",
            "filesAnalyzed": False,
            "licenseConcluded": "OFL-1.1",
            "licenseDeclared": "OFL-1.1",
            "copyrightText": "Copyright 2020 The Open Sans Project Authors",
        },
    ]
    sbom = {
        "spdxVersion": "SPDX-2.3",
        "dataLicense": "CC0-1.0",
        "SPDXID": "SPDXRef-DOCUMENT",
        "name": f"Enemy-Tempest-Reborn-{args.version}-{args.platform}",
        "documentNamespace": namespace,
        "creationInfo": {
            "created": created,
            "creators": ["Tool: scripts/generate_release_metadata.py"],
        },
        "packages": packages,
        "relationships": [
            {
                "spdxElementId": "SPDXRef-DOCUMENT",
                "relationshipType": "DESCRIBES",
                "relatedSpdxElement": "SPDXRef-Package-Reborn",
            },
            *[
                {
                    "spdxElementId": "SPDXRef-Package-Reborn",
                    "relationshipType": "DEPENDS_ON",
                    "relatedSpdxElement": package["SPDXID"],
                }
                for package in packages[1:]
            ],
        ],
    }
    (stage / "SBOM.spdx.json").write_text(
        json.dumps(sbom, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    main()
