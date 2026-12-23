/* One look into the core that libretro has no call for: where the heads of the drives are. */
#include "sysconfig.h"
#include "sysdeps.h"

#include "gui.h"

int enemy_drive_track(int drive);

int enemy_drive_track(int drive) { return gui_data.drives[drive].drive_track; }
