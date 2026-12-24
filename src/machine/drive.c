/* One look into the core that libretro has no call for: where the heads of the drives are. */
#include "sysconfig.h"
#include "sysdeps.h"

#include "gui.h"

int enemy_drive_track(int drive);

int enemy_drive_track(int drive) { return gui_data.drives[drive].drive_track; }

#ifdef __EMSCRIPTEN__
/* In a browser nothing may sleep. The program shows one picture after the other, so there is nothing to wait for. */
void retro_sleep(unsigned msec);
void retro_sleep(unsigned msec) { (void)msec; }
#endif
