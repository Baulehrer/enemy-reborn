# Licences

## This program

The program code of Enemy Reborn is free software under the [GNU General Public License, version 2](LICENSE), because
it contains the Amiga emulator UAE.

## The games

*Enemy: Tempest of Violence* and *Enemy 2: Missing in Action* are by André Wüthrich, Anachronia. Both games, their
intro, the German manual and the artwork in the menus are included with the permission of their author. They are **not**
covered by the GPL.

The intro was recorded from the original disks, picture by picture, and is played back without loss. No Kickstart of
Commodore is included or needed.

The icon of the program was generated from the alien of the cover with the image generation of OpenAI.

## Parts by others

| Part | Licence | Source |
|---|---|---|
| PUAE, the UAE core of the libretro project | GPL 2 | [libretro-uae](https://github.com/libretro/libretro-uae), revision in [cmake/uae.cmake](cmake/uae.cmake) |
| AROS, the free Kickstart inside of PUAE | [AROS Public License 1.1](https://github.com/aros-development-team/AROS/blob/master/LICENSE) | [AROS](https://github.com/aros-development-team/AROS) |
| zlib, LZMA SDK (inside of PUAE) | zlib licence, public domain | with PUAE |
| stb_vorbis by Sean Barrett | public domain | [third_party/stb](third_party/stb) |
| Reborn Kit with its shaders and Open Sans | MIT and other free licences | [reborn-kit](https://github.com/Baulehrer/reborn-kit) |
| SDL 3 | zlib licence | [SDL](https://github.com/libsdl-org/SDL) |

The complete source code of every release is this repository at the tag of the release together with the sources above;
the build downloads exactly these revisions.
