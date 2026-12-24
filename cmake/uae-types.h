/* Gives a few functions of UAE the parameters that their callers use, see uae.cmake. */
#include <stdbool.h>
#define inprec_playdebug_cpu(...) inprec_playdebug_cpu(int mode, unsigned short data)
#define inprec_realtime(...) inprec_realtime(void)
#define inprec_recorddebug_cpu(...) inprec_recorddebug_cpu(int mode, unsigned short data)
#define update_sndboard_sound(...) update_sndboard_sound(float clk)
#define x86_update_sound(...) x86_update_sound(float clk)
