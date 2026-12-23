# Release Packaging

This project can produce portable release bundles for Linux, Windows, and
macOS. The bundles contain the Flutter launcher, Enemy ADFs, AROS ROMs,
FS-UAE profiles and documentation. Runtime files are written to the user's app
data directory, not into the installed package.

## Local Linux build

```bash
VERSION=v1.0.0-rc.1 ./scripts/package_linux_x64.sh
```

Development builds may use `FS_UAE_BUNDLE_BIN`. Release builds fetch and verify
the pinned official portable archive and require its extracted root:

```bash
python3 scripts/fetch_fs_uae_runtime.py --platform linux_x64 --output /tmp/enemy-fs-uae
VERSION=v1.0.0-rc.1 FS_UAE_BUNDLE_ROOT=/tmp/enemy-fs-uae RELEASE_BUILD=1 \
  ./scripts/package_linux_x64.sh
```

Output:

- `dist/Enemy-Tempest-Reborn-<version>-linux-x64.tar.gz`
- `dist/Enemy-Tempest-Reborn-<version>-linux-x64.tar.gz.sha256`

To also create a Linux AppImage, install `appimagetool` and run:

```bash
VERSION=v1.0.0-rc.1 \
FS_UAE_BUNDLE_ROOT=/tmp/enemy-fs-uae \
LINUXDEPLOY=/path/to/pinned/linuxdeploy-x86_64.AppImage \
APPIMAGETOOL=appimagetool \
RELEASE_BUILD=1 \
./scripts/package_linux_appimage.sh
```

Additional output:

- `dist/Enemy-Tempest-Reborn-<version>-linux-x64.AppImage`
- `dist/Enemy-Tempest-Reborn-<version>-linux-x64.AppImage.sha256`

## Windows build

Windows packages must be built on Windows:

```powershell
.\scripts\package_windows_x64.ps1 -Version v1.0.0-rc.1
```

Release builds use the pinned official portable FS-UAE directory:

```powershell
python scripts/fetch_fs_uae_runtime.py --platform windows_x64 --output "$env:TEMP\enemy-fs-uae"
.\scripts\package_windows_x64.ps1 `
  -Version v1.0.0-rc.1 `
  -FsUaeBundleRoot "$env:TEMP\enemy-fs-uae" `
  -ReleaseBuild
```

Output:

- `dist/Enemy-Tempest-Reborn-<version>-windows-x64.zip`
- `dist/Enemy-Tempest-Reborn-<version>-windows-x64.zip.sha256`

To create the Inno Setup installer as well, install Inno Setup 6 and run:

```powershell
.\scripts\package_windows_installer.ps1 `
  -Version v1.0.0-rc.1 `
  -FsUaeBundleRoot "$env:TEMP\enemy-fs-uae" `
  -ReleaseBuild
```

Additional output:

- `dist/Enemy-Tempest-Reborn-<version>-windows-x64-setup.exe`
- `dist/Enemy-Tempest-Reborn-<version>-windows-x64-setup.exe.sha256`

## macOS build

macOS packages must be built on macOS:

```bash
VERSION=v1.0.0-rc.1 ./scripts/package_macos_universal.sh
```

If `FS_UAE_BUNDLE_BIN` points to an executable FS-UAE binary, the package
includes it as `bin/fs-uae/fs-uae`.

Output:

- `dist/Enemy-Tempest-Reborn-<version>-macos-preview.zip`
- `dist/Enemy-Tempest-Reborn-<version>-macos-preview.zip.sha256`

The macOS package remains a preview until both the launcher and bundled FS-UAE
pass native Intel and Apple Silicon runtime gates. A build made on one runner is
not labelled `universal` without that proof.

## GitHub Actions

`.github/workflows/build-release-packages.yml` builds all platform packages via
GitHub Actions. It can be started manually with `workflow_dispatch` and also
runs for version tags matching `v*`. Linux produces both `.tar.gz` and
`.AppImage`; Windows produces both `.zip` and Inno Setup `.exe` installer.

The workflow downloads only the URLs pinned in `packaging/release-inputs.json`,
verifies their SHA-256 values, and refuses Linux/Windows release builds without
the complete runtime. Only matching `v<appVersion>` tags can publish a release;
manual runs upload CI artifacts but do not publish them.

## Current limitation

Linux `.tar.gz` can be built and smoke-tested locally from this repository.
Linux AppImage requires `appimagetool`. Windows and macOS artifacts require
their native build hosts or the GitHub workflow.

Every staged package contains `PACKAGE_CONTENTS.sha256`,
`release-manifest.json`, and `SBOM.spdx.json`. The launcher diagnostics can
verify the content manifest on an installed package.
