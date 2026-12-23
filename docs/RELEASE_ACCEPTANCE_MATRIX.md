# Release 1.0 acceptance matrix

Record the exact artifact SHA-256, clean host version, controller model and
tester for every row. A final `v1.0.0` release requires every Linux and Windows
row to pass and a second-person review. macOS remains Preview.

| Platform | Target | Language | Required proof | Result / tester / date |
|---|---|---|---|---|
| Linux x64 | Enemy 1 | DE | Menu, level start, input, clean exit | Pending |
| Linux x64 | Enemy 1 | EN | Menu, level start, input, clean exit | Pending |
| Linux x64 | Enemy 2 | DE | Menu, level start, input, clean exit | Pending |
| Linux x64 | Enemy 2 | EN | Menu, level start, input, clean exit | Pending |
| Linux x64 | Intro | DE + EN | Complete scenes/audio, return | Pending |
| Windows x64 | Enemy 1 | DE | Menu, level start, input, clean exit | Pending |
| Windows x64 | Enemy 1 | EN | Menu, level start, input, clean exit | Pending |
| Windows x64 | Enemy 2 | DE | Menu, level start, input, clean exit | Pending |
| Windows x64 | Enemy 2 | EN | Menu, level start, input, clean exit | Pending |
| Windows x64 | Intro | DE + EN | Complete scenes/audio, return | Pending |

Per platform, also test every graphics preset once, fullscreen/window mode,
4:3/pixel/stretch, keyboard, gamepad and joystick, package integrity, and
install/upgrade/uninstall with user-data preservation.
