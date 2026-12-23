/* The frontend's files as stdio streams: a path that only the frontend can
 * open (Android's storage access hands over "saf://..." paths) is opened
 * through its VFS and wrapped in a FILE, so the emulator reads it as any other
 * (lr_fopen_hook). fopencookie on glibc, funopen on Android (bionic has
 * it at every API level; funopen64 only from 24) and Apple's libc. Windows
 * has neither, and no such paths, nor does the Switch: there the hook is not set. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "lr_vfs.h"

#include <stdio.h>
#include <string.h>
#include <sys/types.h>

static struct retro_vfs_interface *vfs;

FILE *(*lr_fopen_hook)(const char *path, const char *mode);

int lr_path_has_scheme(const char *path) {
    const char *p = path;
    if (!p || !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z'))) return 0;
    while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '+' || *p == '-' || *p == '.') ++p;
    return !strncmp(p, "://", 3);
}

int lr_vfs_stat(const char *path, long long *size) {
    int32_t sz = 0;
    if (!vfs) return 0;
    const int flags = vfs->stat(path, &sz);
    if (size) {
        *size = sz;
        /* the stat's size is 32 bits: a bigger file's comes from the file */
        if ((flags & RETRO_VFS_STAT_IS_VALID) && !(flags & RETRO_VFS_STAT_IS_DIRECTORY)) {
            struct retro_vfs_file_handle *h = vfs->open(path, RETRO_VFS_FILE_ACCESS_READ, RETRO_VFS_FILE_ACCESS_HINT_NONE);
            if (h) {
                const int64_t n = vfs->size(h);
                if (n >= 0) *size = n;
                vfs->close(h);
            }
        }
    }
    return flags;
}

#if !defined(_WIN32) && !defined(__SWITCH__)
static unsigned vfs_mode(const char *mode) {
    const int plus = strchr(mode, '+') != NULL;
    if (mode[0] == 'r') return plus ? RETRO_VFS_FILE_ACCESS_READ_WRITE | RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING : RETRO_VFS_FILE_ACCESS_READ;
    if (mode[0] == 'a') return RETRO_VFS_FILE_ACCESS_READ_WRITE | RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING;
    return plus ? RETRO_VFS_FILE_ACCESS_READ_WRITE : RETRO_VFS_FILE_ACCESS_WRITE;
}
/* RetroArch's seek returns 0, not the new position (libretro.h says the
 * position): the position is taken from tell, or stdio's own goes wrong
 * by the read-ahead and ftell gives -1. */
static int64_t vfs_seek_to(struct retro_vfs_file_handle *h, int64_t offset, int whence) {
    const int how = whence == SEEK_CUR ? RETRO_VFS_SEEK_POSITION_CURRENT :
                    whence == SEEK_END ? RETRO_VFS_SEEK_POSITION_END : RETRO_VFS_SEEK_POSITION_START;
    if (vfs->seek(h, offset, how) < 0) return -1;
    return vfs->tell(h);
}
#endif

#if defined(__ANDROID__) || defined(__APPLE__) || defined(__FreeBSD__)
static int cookie_read(void *c, char *buffer, int size) {
    const int64_t n = vfs->read(c, buffer, (uint64_t)size);
    return n < 0 ? -1 : (int)n;
}
static int cookie_write(void *c, const char *buffer, int size) {
    const int64_t n = vfs->write(c, buffer, (uint64_t)size);
    return n < 0 ? -1 : (int)n;
}
static fpos_t cookie_seek(void *c, fpos_t offset, int whence) {
    return (fpos_t)vfs_seek_to(c, (int64_t)offset, whence);
}
static int cookie_close(void *c) { return vfs->close(c); }
#elif !defined(_WIN32) && !defined(__SWITCH__)
static ssize_t cookie_read(void *c, char *buffer, size_t size) {
    const int64_t n = vfs->read(c, buffer, size);
    return n < 0 ? -1 : (ssize_t)n;
}
static ssize_t cookie_write(void *c, const char *buffer, size_t size) {
    const int64_t n = vfs->write(c, buffer, size);
    return n < 0 ? 0 : (ssize_t)n;
}
#ifdef __GLIBC__
typedef off64_t cookie_off;
#else
typedef off_t cookie_off;      /* musl */
#endif
static int cookie_seek(void *c, cookie_off *offset, int whence) {
    const int64_t at = vfs_seek_to(c, (int64_t)*offset, whence);
    if (at < 0) return -1;
    *offset = (cookie_off)at;
    return 0;
}
static int cookie_close(void *c) { return vfs->close(c); }
#endif

#if !defined(_WIN32) && !defined(__SWITCH__)
static FILE *vfs_open(const char *path, const char *mode) {
    struct retro_vfs_file_handle *h = vfs->open(path, vfs_mode(mode), RETRO_VFS_FILE_ACCESS_HINT_NONE);
    if (!h) return NULL;
#if defined(__ANDROID__) || defined(__APPLE__) || defined(__FreeBSD__)
    FILE *f = funopen(h, cookie_read, cookie_write, cookie_seek, cookie_close);
#else
    cookie_io_functions_t io = {cookie_read, cookie_write, cookie_seek, cookie_close};
    FILE *f = fopencookie(h, mode, io);
#endif
    if (!f) vfs->close(h);
    return f;
}
#endif

void lr_vfs_init(retro_environment_t environ_cb) {
    struct retro_vfs_interface_info info = {3, NULL};
    if (!environ_cb(RETRO_ENVIRONMENT_GET_VFS_INTERFACE, &info) || !info.iface) return;
    vfs = info.iface;
#if !defined(_WIN32) && !defined(__SWITCH__)
    lr_fopen_hook = vfs_open;
#endif
}
