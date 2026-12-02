/*
 * 86Box libretro core, Switch 2 (libounce): POSIX functions newlib declares
 * (or include/ declares) and libounce lacks. No serial ports there.
 */
#include <errno.h>
#include <termios.h>

int tcgetattr(int fd, struct termios *t) { (void) fd; (void) t; errno = ENOTTY; return -1; }
int tcsetattr(int fd, int a, const struct termios *t) { (void) fd; (void) a; (void) t; errno = ENOTTY; return -1; }
int tcflush(int fd, int q) { (void) fd; (void) q; errno = ENOTTY; return -1; }
int cfsetispeed(struct termios *t, speed_t s) { (void) t; (void) s; return 0; }
int cfsetospeed(struct termios *t, speed_t s) { (void) t; (void) s; return 0; }
