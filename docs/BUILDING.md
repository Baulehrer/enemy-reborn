# Building Enemy Reborn

You need CMake 3.20 and a compiler for C++20 (GCC, Clang or Xcode). The window, the menus and the looks come from the
[Reborn Kit](https://github.com/Baulehrer/reborn-kit). CMake takes it from the folder `reborn-kit` beside this one, or
downloads it.

```sh
cmake -B build/static -DREBORN_STATIC=ON
cmake --build build/static --parallel
ctest --test-dir build/static --output-on-failure
build/static/enemy-reborn
```

With `REBORN_STATIC` CMake downloads SDL in a fixed version and builds it into the program. Without it the SDL 3.4 of the
system is used.

The tests need nothing else, as the games are part of this repository.

## Packages

```sh
cmake --build build/static --target package-files
```

writes the packages for this system to `build/static/packages`. The packages on the releases page are made by GitHub, see
[packages.yml](../.github/workflows/packages.yml): Linux in Ubuntu 22.04, Windows with MinGW in Debian 12, macOS on a Mac,
the browser version with Emscripten.
The same script works at home in a container:

```sh
sh ../reborn-kit/packaging/build.sh linux
sh ../reborn-kit/packaging/build.sh web   # in the container emscripten/emsdk:4.0.20
```

`web` writes the browser version, one HTML file with everything inside.

A tag like `v1.0.0` prepares a release as a draft, with the text of that version from
[CHANGELOG.md](../CHANGELOG.md).

## Where things are

- `src/machine`: the emulated Amiga 1200, without a window. CMake downloads the sources of UAE in a fixed version, see
  `cmake/uae.cmake`.
- `src/app`: menus, disks, saved games, sound and the intro.
- `resources`: the games, the AROS Kickstart, the intro and the pictures of the menu.
- `tools`: small programs that made the lossless recording of the intro. They are not built by default.
