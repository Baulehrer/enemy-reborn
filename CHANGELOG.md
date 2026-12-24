# Changelog

## 1.0.0 — not released yet

- One program instead of a launcher and FS-UAE beside it: the emulated Amiga now runs in the window of the game.
- New name: Enemy Reborn, like the other Reborn ports, with the same start menu and settings.
- A menu in the running game (Esc, or Start on the gamepad): saved games, picture, sound, controls.
- Six slots for saved games at any moment, and "Continue" after the program was closed.
- Loads your own disks (ADF) as well, with recognition of the game, its language and the side.
- Widescreen 16:9 without distortion: both games fill the screen with their own border colour.
- Five looks at the full resolution of the screen, changed at any time with F10.
- All keys and gamepad buttons can be chosen; the second player can use the keyboard or a second gamepad.
- The games start within seconds: what the Amiga loads is not waited for (can be switched off).
- The intro is a lossless recording and needs a tenth of the space.
- Packages for Windows, Linux (x86-64 and ARM64) and macOS (preview), and a browser version in a single file.
- Everything in the package comes from open sources; no Flutter, no FS-UAE and no prepared disks any more.

## 1.0.0-rc.1 (never released)

- Bundled the verified official FS-UAE 3.2.35 portable runtime for Linux and
  Windows release packages instead of relying on a system installation.
- Added managed emulator lifecycle, stop controls, output/exit diagnostics,
  versioned atomic settings and package-integrity verification.
- Added the in-launcher keyboard/gamepad guide, reset action, native desktop
  metadata and new cross-platform application icon.
- Added pinned release inputs, package manifests, SPDX SBOMs, SHA-256 sums,
  provenance attestations and tag/version release gates.
- Kept macOS explicitly marked as Preview pending native runtime acceptance.

## 0.9.5

- Added the decision-complete roadmap and release gates for version 1.0.
- Started consolidating release version handling and CI validation.
- Added managed emulator lifecycle and launcher diagnostics work.
- Replaced the Reborn intro emulator profile with complete German and English
  original-Kickstart video captures including stereo audio.
- Added cross-platform embedded video playback with automatic language
  selection and skip-by-key-or-click behavior.

## 0.8

- Redesigned the launcher for desktop and narrow layouts.
- Added the host launch splash and updated release artwork.

Earlier release history is available from the Git tags.
