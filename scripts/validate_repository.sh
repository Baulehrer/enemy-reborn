#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/scripts/version.sh"
EXPECTED_TAG="${1:-}"

PUBSPEC_VERSION="$(sed -n 's/^version: \([^+]*\).*/\1/p' "$ROOT/launcher/pubspec.yaml")"
if [ "$PUBSPEC_VERSION" != "$APP_VERSION" ]; then
  echo "Version mismatch: app=$APP_VERSION pubspec=$PUBSPEC_VERSION" >&2
  exit 1
fi

if [ -n "$EXPECTED_TAG" ] && [ "$EXPECTED_TAG" != "v$APP_VERSION" ]; then
  echo "Version mismatch: tag=$EXPECTED_TAG app=v$APP_VERSION" >&2
  exit 1
fi

for file in README.md README_DE.md CHANGELOG.md packaging/release-inputs.json docs/ROADMAP_TO_V1.0.md docs/RELEASE_CHECKLIST.md docs/RELEASE_ACCEPTANCE_MATRIX.md docs/INTRO_1.0_ACCEPTANCE.md docs/THIRD_PARTY_SOURCE.md docs/SOURCE_OFFER.md; do
  if [ ! -s "$ROOT/$file" ]; then
    echo "Missing required release document: $file" >&2
    exit 1
  fi
done

python3 -m json.tool "$ROOT/packaging/release-inputs.json" >/dev/null

if [ ! -s "$ROOT/scripts/validate_windows_package.ps1" ]; then
  echo "Missing Windows package validator" >&2
  exit 1
fi

for image in launcher/assets/images/app-icon.png launcher/assets/images/app-icon-256.png launcher/assets/images/app-icon-source.png; do
  if [ ! -s "$ROOT/$image" ]; then
    echo "Missing release artwork: $image" >&2
    exit 1
  fi
done

for config in "$ROOT"/configs/fs-uae/tempestreborn_*.fs-uae; do
  while IFS= read -r value; do
    case "$value" in
      /*) candidate="$value" ;;
      *) candidate="$ROOT/$value" ;;
    esac
    if [ ! -e "$candidate" ]; then
      echo "Missing profile dependency in $(basename "$config"): $value" >&2
      exit 1
    fi
  done < <(sed -n 's/^[[:space:]]*\(data_dir\|kickstart_file\|kickstart_ext_file\|floppy_drive_[0-3]\)[[:space:]]*=[[:space:]]*//p' "$config")
done

for manifest in "$ROOT"/work/kickstart-deps/patches/*/manifest.txt; do
  if [ ! -s "$manifest" ]; then
    echo "Missing patch manifest: $manifest" >&2
    exit 1
  fi
done

if rg -n 'v0\.7\.1|v0\.9\.5|Version 0\.8|Version 0\.8|Version 0\.9\.5' \
  "$ROOT/.github" "$ROOT/README.md" "$ROOT/README_DE.md" \
  "$ROOT/docs/RELEASE_PACKAGING.md"; then
  echo "Stale release version found" >&2
  exit 1
fi

echo "Repository validation passed for $APP_VERSION"
