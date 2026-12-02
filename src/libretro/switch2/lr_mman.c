/*
 * 86Box libretro core, Switch 2 (libounce): mmap for anonymous memory only
 * (include/sys/mman.h). Protection changes are accepted and do nothing.
 */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

void *
mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off)
{
    (void) addr;
    (void) prot;
    (void) fd;
    (void) off;
    if (!(flags & MAP_ANONYMOUS) || !len) {
        errno = ENOSYS;
        return MAP_FAILED;
    }
    void *p = aligned_alloc(4096, (len + 4095) & ~(size_t) 4095);
    if (!p) {
        errno = ENOMEM;
        return MAP_FAILED;
    }
    memset(p, 0, len);
    return p;
}

int
munmap(void *addr, size_t len)
{
    (void) len;
    free(addr);
    return 0;
}

int
mprotect(void *addr, size_t len, int prot)
{
    (void) addr;
    (void) len;
    (void) prot;
    return 0;
}
