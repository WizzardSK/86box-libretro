/* The frontend's VFS for the paths only it can open (lr_vfs.c): a path with
 * a scheme ("saf://...", as Android's storage access hands it over). */
#ifndef LR_VFS_H
#define LR_VFS_H
#include <stdio.h>
#include "libretro.h"

/* Opens a path with a scheme through the frontend's VFS as a FILE; NULL when
 * the frontend offers no VFS or stdio cannot wrap it here. */
extern FILE *(*lr_fopen_hook)(const char *path, const char *mode);

/* Whether the path starts with a scheme and "://" (RFC 3986). */
int lr_path_has_scheme(const char *path);

/* The frontend's stat of such a path: RETRO_VFS_STAT_* flags (0 when it does
 * not exist or there is no VFS), and the size in *size when not NULL. */
int lr_vfs_stat(const char *path, long long *size);

/* Asks the frontend for its VFS (version 3) and, where stdio can wrap it,
 * sets lr_fopen_hook. */
void lr_vfs_init(retro_environment_t environ_cb);
#endif
