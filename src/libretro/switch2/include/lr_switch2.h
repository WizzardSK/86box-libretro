/* Forced into the C sources of the Switch 2 build: what newlib leaves out. */
#ifndef LR86BOX_SWITCH2_H
#define LR86BOX_SWITCH2_H
#include <time.h>
time_t timegm(struct tm *tm);
#endif
