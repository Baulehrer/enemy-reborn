#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/scripts/version.sh"
OUT_DIR="${OUT_DIR:-${ROOT}/dist}"
APPIMAGETOOL="${APPIMAGETOOL:-appimagetool}"
LINUXDEPLOY="${LINUXDEPLOY:-}"
RELEASE_BUILD="${RELEASE_BUILD:-0}"

VERSION="$VERSION" OUT_DIR="$OUT_DIR" \
  FS_UAE_BUNDLE_BIN="${FS_UAE_BUNDLE_BIN:-}" \
  FS_UAE_BUNDLE_ROOT="${FS_UAE_BUNDLE_ROOT:-}" \
  RELEASE_BUILD="${RELEASE_BUILD:-0}" \
  "$ROOT/scripts/package_linux_x64.sh"

PKG="Enemy-Tempest-Reborn-${VERSION}-linux-x64"
STAGE="${OUT_DIR}/${PKG}"
APPDIR="${OUT_DIR}/Enemy-Tempest-Reborn.AppDir"
APPIMAGE="${OUT_DIR}/Enemy-Tempest-Reborn-${VERSION}-linux-x64.AppImage"
APPIMAGE_SUM="${APPIMAGE}.sha256"

if [ ! -d "$STAGE" ]; then
  echo "Linux package stage not found: $STAGE" >&2
  exit 2
fi

rm -rf "$APPDIR" "$APPIMAGE" "$APPIMAGE_SUM"
mkdir -p "$APPDIR/usr/share/enemy-tempest-reborn" "$APPDIR/usr/share/applications" "$APPDIR/usr/share/icons/hicolor/256x256/apps"

rsync -a "$STAGE/" "$APPDIR/usr/share/enemy-tempest-reborn/"
cp "$ROOT/launcher/assets/images/app-icon-256.png" "$APPDIR/enemy-tempest-reborn.png"
cp "$ROOT/launcher/assets/images/app-icon-256.png" "$APPDIR/usr/share/icons/hicolor/256x256/apps/enemy-tempest-reborn.png"

cat >"$APPDIR/AppRun" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
APP_ROOT="$HERE/usr/share/enemy-tempest-reborn"
cd "$APP_ROOT"
exec "$APP_ROOT/run-linux.sh" "$@"
EOF
chmod +x "$APPDIR/AppRun"

cat >"$APPDIR/enemy-tempest-reborn.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Enemy: Tempest Reborn
Comment=Enemy Amiga launcher and FS-UAE package
Exec=AppRun
Icon=enemy-tempest-reborn
Categories=Game;
Terminal=false
EOF
cp "$APPDIR/enemy-tempest-reborn.desktop" "$APPDIR/usr/share/applications/enemy-tempest-reborn.desktop"

if [ -n "$LINUXDEPLOY" ]; then
  # Avoid linuxdeploy's bundled old strip binary rejecting newer ELF RELR
  # sections. Release binaries are already built in release mode.
  APPIMAGE_EXTRACT_AND_RUN=1 NO_STRIP=1 "$LINUXDEPLOY" \
    --appdir "$APPDIR" \
    --executable "$APPDIR/usr/share/enemy-tempest-reborn/launcher/enemy-tempest-reborn" \
    --executable "$APPDIR/usr/share/enemy-tempest-reborn/bin/fs-uae/FS-UAE/Linux/x86-64/fs-uae" \
    --desktop-file "$APPDIR/enemy-tempest-reborn.desktop" \
    --icon-file "$APPDIR/enemy-tempest-reborn.png"
elif [ "$RELEASE_BUILD" = "1" ]; then
  echo "RELEASE_BUILD=1 requires a pinned linuxdeploy executable" >&2
  exit 2
fi

# Reuse linuxdeploy's patched executables and collected libraries for the
# portable tarball as well as the AppImage.
if [ -d "$APPDIR/usr/lib" ]; then
  mkdir -p "$STAGE/lib"
  rsync -a "$APPDIR/usr/lib/" "$STAGE/lib/"
  rsync -a --delete "$APPDIR/usr/share/enemy-tempest-reborn/launcher/" "$STAGE/launcher/"
  (
    cd "$STAGE"
    find . -type f ! -name PACKAGE_CONTENTS.sha256 -print0 \
      | sort -z \
      | xargs -0 sha256sum >PACKAGE_CONTENTS.sha256
  )
  bash "$ROOT/scripts/validate_linux_package.sh" "$STAGE"
  ARCHIVE="${OUT_DIR}/${PKG}.tar.gz"
  ARCHIVE_SUM="${ARCHIVE}.sha256"
  tar -C "$OUT_DIR" -czf "$ARCHIVE" "$PKG"
  (
    cd "$OUT_DIR"
    sha256sum "$(basename "$ARCHIVE")" >"$(basename "$ARCHIVE_SUM")"
  )
fi

APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGETOOL" "$APPDIR" "$APPIMAGE"
chmod +x "$APPIMAGE"
(
  cd "$OUT_DIR"
  sha256sum "$(basename "$APPIMAGE")" >"$(basename "$APPIMAGE_SUM")"
)

printf '%s\n' "$APPIMAGE"
printf '%s\n' "$APPIMAGE_SUM"
