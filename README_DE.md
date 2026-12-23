# Enemy: Tempest Reborn

Version 1.0.0-rc.1

Enemy: Tempest Reborn ist ein einfaches Launcher-Paket, um Enemy 1 und Enemy 2
ueber FS-UAE zu spielen. Ziel ist ein unkomplizierter Start mit klarem Menue,
vorbereiteten Einstellungen und einigen Grafik-Presets.

![Enemy: Tempest Reborn Launcher](docs/images/tempest-reborn-launcher.png)

![Enemy: Tempest Reborn Start-Splash](docs/images/tempest-reborn-splash.png)

## Features

- Enemy 1: Tempest of Violence
- Enemy 2: Missing in Action
- Deutsche und englische Spielversionen
- Vollstaendige deutsche und englische Enemy-1-Introvideos, aufgenommen unter
  Original-Kickstart
- Fullscreen als Standard
- Vorbereitete Grafik-Presets:
  - Original
  - Retro
  - Retro Plus
  - Enhanced
  - Enhanced Plus
- Tastatur-, Joystick- und Gamepad-Profile
- Integrierte Steuerungshilfe und direkter Link zum deutschen Handbuch
- Verwalteter FS-UAE-Prozess mit Beenden-Aktion, Exit-Status und Ausgabediagnose
- Versionierte, atomar gespeicherte Einstellungen mit sicherem Zurücksetzen
- Paket-Integritätsprüfung aus der Diagnoseansicht
- Levelauswahl fuer normales Spielen vorbereitet
- Kurzer Host-Start-Splash, waehrend FS-UAE startet
- Sauberer Amiga-CLI-Splash statt rohem AROS-Boottext
- Windows-Installer
- Linux-AppImage
- Portable Pakete fuer Linux und Windows
- macOS-Preview-Paket

## Das Menue

Im Menue waehlst du Spiel, Sprache, Grafik-Preset, Bildschirmmodus und
Steuerung, bevor FS-UAE gestartet wird.

Enemy 1 startet direkt ins Spielmenue. Das Intro ist ein eigener Menuepunkt und
spielt die mitgelieferte Original-Kickstart-Aufnahme ab, ohne FS-UAE zu starten.
Eine beliebige Taste oder ein Mausklick fuehrt zurueck zum Launcher.

Die Grafik-Presets sind bewusst einfach gehalten:

- Original zeigt den klassischen scharfen Look.
- Retro nutzt eine CRT-artige Darstellung.
- Enhanced glaettet die Pixelgrafik staerker.

## Steuerung

Tastatur, Joystick und Gamepad koennen im Menue ausgewaehlt werden. Die
Tastatur nutzt Cursor-Tasten und WASD fuer Bewegung. Gamepad und Joystick sind
naeher am klassischen Amiga-Spielgefuehl.

## Bekannte Hinweise

Die Spiele selbst sind um die getesteten AROS-/FS-UAE-Profile und vorbereiteten
ADF-Patches herum paketiert. Die Introvideos sind abgeleitete Aufnahmen; ein
Commodore-Kickstart-ROM wird nicht mitgeliefert.

## Release-Pipeline

Das Projekt nutzt GitHub Actions fuer die Release-Pakete. Ein passender
Release-Tag baut Linux und Windows aus gepinnten portablen FS-UAE-3.2.35-
Archiven, erzeugt Manifeste, eine SPDX-SBOM, SHA-256-Dateien und
Provenienz-Attestierungen und veroeffentlicht danach ein unveraenderliches
GitHub-Release. macOS bleibt bis zur bestaetigten nativen Laufzeitmatrix ein
manuell gebautes Preview.

Unterstuetzte Release-Ziele sind Windows 10/11 x64 und 64-Bit-Linux-
Distributionen, die mit der Ubuntu-22.04-Build-Basis kompatibel sind. Nach dem
Download arbeitet das Paket offline. Verbleibende RC-Abnahmepunkte stehen in
`docs/RELEASE_CHECKLIST.md`.

## Dank

Danke an das AROS-Projekt fuer die freie Amiga-kompatible Systemarbeit, die
dieses Paket moeglich macht.

Danke an FS-UAE fuer die Emulator-Basis der Release-Pakete.

Besonderer Dank an André Wüthrich <anachronia@gmail.com> fuer Enemy und
Anachronia.

## Lizenz

Siehe `LICENSES.md` fuer die enthaltenen Lizenzen und Hinweise zu Drittteilen.
