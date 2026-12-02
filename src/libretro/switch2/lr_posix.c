/*
 * 86Box libretro core, Switch 2 (libounce): POSIX functions newlib declares
 * (or include/ declares) and libounce lacks. No serial ports there.
 */
#include <errno.h>
#include <stdint.h>
#include <termios.h>
#include <time.h>

int tcgetattr(int fd, struct termios *t) { (void) fd; (void) t; errno = ENOTTY; return -1; }
int tcsetattr(int fd, int a, const struct termios *t) { (void) fd; (void) a; (void) t; errno = ENOTTY; return -1; }
int tcflush(int fd, int q) { (void) fd; (void) q; errno = ENOTTY; return -1; }
int cfsetispeed(struct termios *t, speed_t s) { (void) t; (void) s; return 0; }
int cfsetospeed(struct termios *t, speed_t s) { (void) t; (void) s; return 0; }
void cfmakeraw(struct termios *t) { (void) t; }
int posix_openpt(int flags) { (void) flags; errno = ENOSYS; return -1; }
int grantpt(int fd) { (void) fd; errno = ENOSYS; return -1; }
int unlockpt(int fd) { (void) fd; errno = ENOSYS; return -1; }
char *ptsname(int fd) { (void) fd; errno = ENOSYS; return 0; }

/* struct tm in UTC to seconds since 1970 (newlib has no timegm) */
time_t
timegm(struct tm *tm)
{
    int64_t y = tm->tm_year + 1900, m = tm->tm_mon + 1;
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + tm->tm_mday - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const int64_t days = era * 146097 + doe - 719468;
    return (time_t) (days * 86400 + tm->tm_hour * 3600 + tm->tm_min * 60 + tm->tm_sec);
}

/* No processes, pipes or FIFOs there */
#include <stdio.h>
#include <pthread.h>
#include <spawn.h>
#include <unistd.h>
FILE *popen(const char *cmd, const char *mode) { (void) cmd; (void) mode; errno = ENOSYS; return 0; }
int pclose(FILE *f) { (void) f; errno = ECHILD; return -1; }
int pipe(int fds[2]) { (void) fds; errno = ENOSYS; return -1; }
int mkfifo(const char *path, mode_t mode) { (void) path; (void) mode; errno = ENOSYS; return -1; }
int posix_spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *fa, const posix_spawnattr_t *attr, char *const argv[], char *const envp[])
{ (void) pid; (void) path; (void) fa; (void) attr; (void) argv; (void) envp; return ENOSYS; }
int posix_spawnp(pid_t *pid, const char *file, const posix_spawn_file_actions_t *fa, const posix_spawnattr_t *attr, char *const argv[], char *const envp[])
{ (void) pid; (void) file; (void) fa; (void) attr; (void) argv; (void) envp; return ENOSYS; }
int pthread_setname_np(pthread_t t, const char *name) { (void) t; (void) name; return 0; }

/* The few sysconf values 86Box asks for */
long
sysconf(int name)
{
    switch (name) {
#ifdef _SC_NPROCESSORS_ONLN
        case _SC_NPROCESSORS_ONLN:
#endif
#ifdef _SC_NPROCESSORS_CONF
        case _SC_NPROCESSORS_CONF:
#endif
            return 4;
#ifdef _SC_PAGESIZE
        case _SC_PAGESIZE:
            return 4096;
#endif
        default:
            errno = EINVAL;
            return -1;
    }
}
