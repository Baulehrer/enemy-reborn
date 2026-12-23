#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/scripts/version.sh"
PKG="Enemy-Tempest-Reborn-${VERSION}-linux-x64"
OUT_DIR="${OUT_DIR:-${ROOT}/dist}"
STAGE="${OUT_DIR}/${PKG}"
ARCHIVE="${OUT_DIR}/${PKG}.tar.gz"
SUM="${ARCHIVE}.sha256"
FS_UAE_BUNDLE_BIN="${FS_UAE_BUNDLE_BIN:-}"
FS_UAE_BUNDLE_ROOT="${FS_UAE_BUNDLE_ROOT:-}"
RELEASE_BUILD="${RELEASE_BUILD:-0}"

if [ "$RELEASE_BUILD" = "1" ] && [ -z "$FS_UAE_BUNDLE_ROOT" ]; then
  echo "RELEASE_BUILD=1 requires the pinned portable FS-UAE bundle root" >&2
  exit 2
fi

mkdir -p "$OUT_DIR"
rm -rf "$STAGE" "$ARCHIVE" "$SUM"
mkdir -p "$STAGE"

(
  cd "$ROOT/launcher"
  flutter build linux
)

rsync -a "$ROOT/launcher/build/linux/x64/release/bundle/" "$STAGE/launcher/"
rsync -a "$ROOT/configs" "$STAGE/"
rsync -a "$ROOT/assets" "$STAGE/"
rsync -a "$ROOT/roms" "$STAGE/"
mkdir -p "$STAGE/work/kickstart-deps"
rsync -a "$ROOT/work/kickstart-deps/patches" "$STAGE/work/kickstart-deps/"
rsync -a "$ROOT/docs" "$STAGE/"
cp "$ROOT/README.md" "$ROOT/README_DE.md" "$ROOT/LICENSES.md" "$STAGE/"

if [ -n "$FS_UAE_BUNDLE_ROOT" ]; then
  FS_UAE_PORTABLE_BIN="$FS_UAE_BUNDLE_ROOT/FS-UAE/Linux/x86-64/fs-uae"
  if [ ! -x "$FS_UAE_PORTABLE_BIN" ]; then
    echo "Pinned portable FS-UAE executable is missing: $FS_UAE_PORTABLE_BIN" >&2
    exit 2
  fi
  mkdir -p "$STAGE/bin/fs-uae"
  rsync -a "$FS_UAE_BUNDLE_ROOT/FS-UAE" "$STAGE/bin/fs-uae/"
  FS_UAE_VERSION="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["fs_uae"]["version"])' "$ROOT/packaging/release-inputs.json")"
  {
    echo "Bundled official portable FS-UAE runtime"
    echo "version=$FS_UAE_VERSION"
    echo "platform=linux_x64"
    echo "binary_sha256=$(sha256sum "$FS_UAE_PORTABLE_BIN" | cut -d' ' -f1)"
    echo "inputs=packaging/release-inputs.json"
  } >"$STAGE/bin/fs-uae/BUNDLE_INFO.txt"
elif [ -n "$FS_UAE_BUNDLE_BIN" ]; then
  if [ ! -x "$FS_UAE_BUNDLE_BIN" ]; then
    echo "FS_UAE_BUNDLE_BIN is not executable: $FS_UAE_BUNDLE_BIN" >&2
    exit 2
  fi
  mkdir -p "$STAGE/bin/fs-uae"
  cp "$FS_UAE_BUNDLE_BIN" "$STAGE/bin/fs-uae/fs-uae"
  chmod +x "$STAGE/bin/fs-uae/fs-uae"
  if [ -d /usr/share/fs-uae ]; then
    mkdir -p "$STAGE/bin/share"
    rsync -a /usr/share/fs-uae "$STAGE/bin/share/"
  fi
  if [ -f /usr/share/doc/fs-uae/COPYING ]; then
    cp /usr/share/doc/fs-uae/COPYING "$STAGE/bin/fs-uae/COPYING"
  fi
  if [ -f /usr/share/doc/fs-uae/README ]; then
    cp /usr/share/doc/fs-uae/README "$STAGE/bin/fs-uae/README"
  fi
  {
    echo "Bundled FS-UAE binary"
    echo "source_path=$FS_UAE_BUNDLE_BIN"
    echo "sha256=$(sha256sum "$FS_UAE_BUNDLE_BIN" | cut -d' ' -f1)"
    "$FS_UAE_BUNDLE_BIN" --version 2>/dev/null | sed 's/^/version=/'
  } >"$STAGE/bin/fs-uae/BUNDLE_INFO.txt"
fi

cat >"$STAGE/run-linux.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR"
export LD_LIBRARY_PATH="$DIR/lib:$DIR/launcher/lib:${LD_LIBRARY_PATH:-}"
exec "$DIR/launcher/enemy-tempest-reborn"
EOF
chmod +x "$STAGE/run-linux.sh"

cat >"$STAGE/PACKAGE_README.txt" <<EOF
Enemy: Tempest Reborn ${VERSION} Linux x64

Start:
  ./run-linux.sh

If bin/fs-uae/fs-uae is present, the launcher uses that bundled emulator.
Runtime files are written to the user's application data directory.
EOF

python3 "$ROOT/scripts/generate_release_metadata.py" \
  "$STAGE" --platform linux_x64 --version "$VERSION"

(
  cd "$STAGE"
  find . -type f ! -name PACKAGE_CONTENTS.sha256 -print0 \
    | sort -z \
    | xargs -0 sha256sum >PACKAGE_CONTENTS.sha256
)

if [ -n "$FS_UAE_BUNDLE_ROOT" ] || [ -n "$FS_UAE_BUNDLE_BIN" ]; then
  bash "$ROOT/scripts/validate_linux_package.sh" "$STAGE"
fi

tar -C "$OUT_DIR" -czf "$ARCHIVE" "$PKG"
(
  cd "$OUT_DIR"
  sha256sum "$(basename "$ARCHIVE")" >"$(basename "$SUM")"
)

printf '%s\n' "$ARCHIVE"
printf '%s\n' "$SUM"
