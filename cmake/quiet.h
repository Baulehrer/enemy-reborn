/* Forced into sources of the core that still print what they do. */
#include <stdio.h>
#undef printf
#define printf(...) ((void)0)
