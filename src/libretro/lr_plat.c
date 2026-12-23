/* Platform layer of the libretro core: src/unix/sdl_plat.c and sdl_plat_unix.c without SDL, with the
 * user data, ROM and asset paths under the frontend's system directory (lr_data_dir). */
#ifndef _GNU_SOURCE
#    define _GNU_SOURCE
#endif
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
#    include <direct.h>
#    include <windows.h>
#endif

#include <86box/86box.h>
#include <time.h>
#include <unistd.h>
#include "lr_core.h"
#include "lr_vfs.h"
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/config.h>
#include <86box/hdc_ide.h>
#include <86box/hdd.h>
#include <86box/path.h>
#include <86box/plat.h>
#include <86box/ui.h>
#include <86box/version.h>
#include "cpu.h"


/*
 * File system manipulation
 */

int
plat_getcwd(char *bufp, int max)
{
    return getcwd(bufp, max) != 0;
}

int
plat_chdir(char *str)
{
    return chdir(str);
}

/* A path only the frontend can open (Android's saf://) goes through its VFS */
FILE *
plat_fopen(const char *path, const char *mode)
{
    if (lr_fopen_hook && lr_path_has_scheme(path))
        return lr_fopen_hook(path, mode);
    return fopen(path, mode);
}

FILE *
plat_fopen64(const char *path, const char *mode)
{
    return plat_fopen(path, mode);
}

int
plat_dir_check(char *path)
{
    if (lr_path_has_scheme(path))
        return (lr_vfs_stat(path, NULL) & RETRO_VFS_STAT_IS_DIRECTORY) != 0;
    struct stat stats;
    if (stat(path, &stats) < 0)
        return 0;
    return S_ISDIR(stats.st_mode);
}

int
plat_file_check(const char *path)
{
    if (lr_path_has_scheme(path)) {
        const int flags = lr_vfs_stat(path, NULL);
        return (flags & RETRO_VFS_STAT_IS_VALID) && !(flags & RETRO_VFS_STAT_IS_DIRECTORY);
    }
    struct stat stats;
    if (stat(path, &stats) < 0)
        return 0;
    return !S_ISDIR(stats.st_mode);
}

int
plat_dir_create(char *path)
{
#ifdef _WIN32
    return mkdir(path);
#else
    return mkdir(path, S_IRWXU);
#endif
}

void
plat_remove(char *path)
{
    remove(path);
}

/*
 * String localization
 */

char *
plat_get_string(int i)
{
    switch (i) {
        case STRING_PCAP_ERROR_NO_DEVICES:
            return "No PCap devices found. Make sure libpcap is installed and that you are on a libpcap-compatible network connection.";
        case STRING_PCAP_ERROR_INVALID_DEVICE:
            return "Invalid PCap device. Make sure libpcap is installed and that you are on a libpcap-compatible network connection.";
        case STRING_GHOSTSCRIPT_ERROR:
            return "Unable to initialize Ghostscript. libgs is required for automatic conversion of PostScript files to PDF.\n\nAny documents sent to the generic PostScript printer will be saved as PostScript (.ps) files.";
        case STRING_GHOSTPCL_ERROR:
            return "Unable to initialize GhostPCL. libgpcl6 is required for automatic conversion of PCL files to PDF.\n\nAny documents sent to the generic PCL printer will be saved as Printer Command Language (.pcl) files.";
        case STRING_HW_NOT_AVAILABLE_MACHINE:
            return "Machine \"%s\" is not available due to missing ROMs in the roms/machines directory. Switching to an available machine.";
        case STRING_HW_NOT_AVAILABLE_VIDEO:
            return "Video card \"%s\" is not available due to missing ROMs in the roms/video directory. Switching to an available video card.";
        case STRING_HW_NOT_AVAILABLE_DEVICE:
            return "Device \"%s\" is not available due to missing ROMs. Ignoring the device.";
        case STRING_HW_NOT_AVAILABLE_TITLE:
            return "Hardware not available";
        case STRING_UNSUPPORTED_TITLE:
            return "Unsupported Hardware";
        case STRING_UNSUPPORTED_TEXT:
            return "Hardware in this machine profile is not supported by this current build of 86Box.";
        case STRING_UNSUPPORTED_OTHERS:
            return "(and %i others)";
        case STRING_UNSUPPORTED_REPLACE:
            return "Loading the configuration anyway will replace the machine and overwrite the existing configuration.";
        case STRING_UNSUPPORTED_REMOVE:
            return "Loading the configuration anyway will remove these components and overwrite the existing configuration.";
        case STRING_UNSUPPORTED_REPLACE_REMOVE:
            return "Loading the configuration anyway will replace the machine, remove the other components and overwrite the existing configuration.";
        case STRING_UNSUPPORTED_CONTINUE:
            return "Do you want to continue?";
        case STRING_UNSUPPORTED_MACHINE:
            return "Machine type \"%s\"";
        case STRING_UNSUPPORTED_VIDEO:
            return "Video card \"%s\"";
        case STRING_UNSUPPORTED_KEYBOARD:
            return "Keyboard \"%s\"";
        case STRING_UNSUPPORTED_MOUSE:
            return "Mouse \"%s\"";
        case STRING_UNSUPPORTED_TABLET:
            return "Tablet \"%s\"";
        case STRING_UNSUPPORTED_JOYSTICK:
            return "Joystick \"%s\"";
        case STRING_UNSUPPORTED_SOUND:
            return "Sound card \"%s\"";
        case STRING_UNSUPPORTED_MIDI_OUT:
            return "MIDI output device \"%s\"";
        case STRING_UNSUPPORTED_MIDI_IN:
            return "MIDI input device \"%s\"";
        case STRING_UNSUPPORTED_NETWORK:
            return "Network card \"%s\"";
        case STRING_UNSUPPORTED_SERIAL:
            return "Serial port device \"%s\"";
        case STRING_UNSUPPORTED_PARALLEL:
            return "Parallel port device \"%s\"";
        case STRING_UNSUPPORTED_GAMEPORT:
            return "Game port \"%s\"";
        case STRING_UNSUPPORTED_SCSI:
            return "SCSI card \"%s\"";
        case STRING_UNSUPPORTED_FDC:
            return "Floppy controller \"%s\"";
        case STRING_UNSUPPORTED_HDC:
            return "Disk controller \"%s\"";
        case STRING_UNSUPPORTED_CDROM_INTERFACE:
            return "CD-ROM interface \"%s\"";
        case STRING_UNSUPPORTED_MEMORY:
            return "Memory expansion card \"%s\"";
        case STRING_UNSUPPORTED_ROM:
            return "ROM expansion card \"%s\"";
        case STRING_UNSUPPORTED_RTC:
            return "RTC card \"%s\"";
        case STRING_NET_ERROR:
            return "Failed to initialize network driver:\n\n%s\n\nThe network configuration will be switched to the null driver.";
        case STRING_ESCP_ERROR:
            return "Unable to find Dot-Matrix fonts. TrueType fonts in the \"roms/printer/fonts\" directory are required for the emulation of the Generic ESC/P 2 Dot-Matrix Printer.";
        case STRING_EDID_READ_ERROR:
            return "EDID file \"%s\" is invalid.";
        case STRING_EDID_TOO_LARGE:
            return "EDID file \"%s\" is too large.";
        case STRING_CDROM_OPEN_ISO_ERROR:
            return "Unable to open image or folder \"%s\".";
        case STRING_CDROM_OPEN_CUE_ERROR:
            return "Unable to open cue sheet \"%s\".";
        case STRING_CDROM_OPEN_MDS_ERROR:
            return "Unable to open MDS file \"%s\".";
        case STRING_CDROM_LOAD_IMAGE_ERROR:
            return "Unable to load CD-ROM image \"%s\".";
        case STRING_CDROM_LOAD_MDSX_ERROR:
            return "Unable to load image \"%s\": mdsx.so is missing, which is required for Daemon Tools MDS v2 and MDX image support.";
        case STRING_CDROM_LOAD_AARU_ERROR:
            return "Unable to load image \"%s\": libaaruformat.so is missing, which is required for Aaru format image support.";
        case STRING_CDROM_DVD_IN_CD_DRIVE:
            return "The DVD image \"%s\" has been inserted into a drive that does not support DVD media and will be ignored.";
        case STRING_CHARDEV_CONNECT_ERROR:
            return "%s: Could not connect to %s: %s";
        case STRING_CHARDEV_CREATE_ERROR:
            return "%s: Could not create %s: %s";
        case STRING_CHARDEV_ATTACHED:
            return "%s: Attached to %s";
        case STRING_CHARDEV_VCON_IN_USE:
            return "%s: Virtual console already in use by %s";
        case STRING_CHARDEV_TERMINAL_ERROR:
            return "%s: Could not create terminal: %s";
#ifdef USE_VFIO
        case STRING_VFIO_NO_CONTAINER:
            return "VFIO: Could not open /dev/vfio/vfio: %s. Make sure the vfio-pci module is loaded.";
        case STRING_VFIO_INVALID_LOCATION:
            return "VFIO %s: Invalid device location.";
        case STRING_VFIO_DEVICE_NOT_FOUND:
            return "VFIO %s: Device not found.";
        case STRING_VFIO_NO_IOMMU_GROUP:
            return "VFIO %s: Device has no IOMMU group. Make sure VT-d or IOMMU is enabled on your system.";
        case STRING_VFIO_NOT_BOUND:
            return "VFIO %s: Device is not bound to vfio-pci.";
        case STRING_VFIO_GROUP_OPEN_ERROR:
            return "VFIO %s: Could not open IOMMU group %d: %s";
        case STRING_VFIO_GROUP_NOT_VIABLE:
            return "VFIO %s: IOMMU group %d is not viable. All devices in the group must be bound to vfio-pci.";
        case STRING_VFIO_DMA_ERROR:
            return "VFIO: Could not map guest memory for DMA: %s. The locked memory limit (ulimit -l) may be too low.";
        case STRING_VFIO_ROM_FILE_FALLBACK:
            return "VFIO %s: Could not read ROM file \"%s\"; using the device's own ROM.";
        case STRING_VFIO_ROM_FILE_DISABLED:
            return "VFIO %s: Could not read ROM file \"%s\"; the ROM is disabled.";
        case STRING_VFIO_ROM_INVALID:
            return "VFIO %s: The ROM looks invalid. A custom ROM can be loaded through the VFIO settings.";
        case STRING_VFIO_SETUP_QUESTION:
            return "VFIO: These devices must be bound to vfio-pci, which requires administrator rights:\n\n%s\nBind them now?";
        case STRING_VFIO_SETUP_ACCESS:
            return "VFIO: Administrator rights are required to give 86Box access to the passed-through devices. Continue?";
        case STRING_VFIO_SETUP_GROUP:
            return "These devices were not selected, but share an IOMMU group with a selected device, so they will be bound as well:";
        case STRING_VFIO_SETUP_REFUSED:
            return "VFIO %s: IOMMU group %d also contains %s, which the host needs. The group will not be bound to vfio-pci.";
        case STRING_VFIO_SETUP_FAILED:
            return "VFIO: Could not prepare the devices for passthrough:\n%s";
        case STRING_VFIO_SETUP_MANUAL:
            return "VFIO: Administrator rights could not be requested. To prepare the devices for passthrough, run this command, then hard reset:\n\n%s";
#endif
    }
    return "";
}

/* Converts the language code string to a numeric language ID */
int
plat_language_code(UNUSED(char *langcode))
{
    /* or maybe not */
    return 0;
}

/* Converts the numeric language ID to a language code string */
void
plat_language_code_r(UNUSED(int id), UNUSED(char *outbuf), UNUSED(int len))
{
    /* or maybe not */
    return;
}

/*
 * Path manipulation
 */

void
path_slash(char *path)
{
    if (path[strlen(path) - 1] != '/') {
        strcat(path, "/");
    }
    path_normalize(path);
}

const char *
path_get_slash(char *path)
{
    char *ret = "";

    if (path[strlen(path) - 1] != '/')
        ret = "/";

    return ret;
}

/* Return the last element of a pathname. */
char *
path_get_basename(const char *path)
{
    int c = (int) strlen(path);

    while (c > 0) {
        if (path[c] == '/')
            return ((char *) &path[c + 1]);
        c--;
    }

    return ((char *) path);
}

char *
path_get_filename(char *s)
{
    int c = strlen(s) - 1;

    while (c > 0) {
        if (s[c] == '/' || s[c] == '\\')
            return (&s[c + 1]);
        c--;
    }

    return s;
}

char *
path_get_extension(char *s)
{
    int c = strlen(s) - 1;

    if (c <= 0)
        return s;

    while (c && s[c] != '.')
        c--;

    if (!c)
        return (&s[strlen(s)]);

    return (&s[c + 1]);
}

void
path_append_filename(char *dest, const char *s1, const char *s2)
{
    strcpy(dest, s1);
    path_slash(dest);
    strcat(dest, s2);
}

void
path_get_dirname(char *dest, const char *path)
{
    int   c   = (int) strlen(path);
    char *ptr = (char *) path;

    while (c > 0) {
        if (path[c] == '/' || path[c] == '\\') {
            ptr = (char *) &path[c];
            break;
        }
        c--;
    }

    /* Copy to destination. */
    while (path < ptr)
        *dest++ = *path++;
    *dest = '\0';
}

/*
 * Common locations
 */

void
plat_get_exe_name(char *s, int size)
{
    snprintf(s, size, "%s" EMU_NAME, lr_data_dir());
}

void
plat_get_global_config_dir(char *outbuf, const size_t len)
{
    return plat_get_global_data_dir(outbuf, len);
}

void
plat_get_vmm_dir(char *outbuf, const size_t len)
{
    // Return empty string. The core has no VM manager
    if (len > 0)
        outbuf[0] = 0;
}

/*
 * Timer functions
 */

uint64_t
plat_timer_read(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t) ts.tv_sec * 1000000000ULL + (uint64_t) ts.tv_nsec;
}

static uint64_t
plat_get_ticks_common(void)
{
    static int first_use = 1;
    static uint64_t starting_time;
    static uint64_t frequency;

    uint64_t ending_time;
    uint64_t elapsed_microseconds;

    if (first_use) {
        frequency     = 1000000000ULL;
        starting_time = plat_timer_read();
        first_use     = 0;
    }
    ending_time          = plat_timer_read();
    elapsed_microseconds = ((ending_time - starting_time) * 1000000) / frequency;

    return elapsed_microseconds;
}

uint32_t
plat_get_ticks(void)
{
    return (uint32_t) (plat_get_ticks_common() / 1000);
}

void
plat_delay_ms(uint32_t count)
{
    usleep(count * 1000);
}

/*
 * Emulator support
 */

void
plat_power_off(void)
{
    confirm_exit_cmdl = 0;
    ide_wait_for_async_reads();
    hdd_image_sync_all();
    nvr_save();
    config_save();

    /* Deduct a sufficiently large number of cycles that no instructions will
       run before the main thread is terminated */
    cycles -= 99999999;

    cpu_thread_run = 0;
    lr_powered_off = 1;
}

char *
plat_vidapi_name(UNUSED(int i))
{
    return "default";
}

void
plat_get_cpu_string(char *outbuf, uint8_t len)
{
    char cpu_string[] = "Unknown";

    strncpy(outbuf, cpu_string, len);
}

/*
 * Miscellaneous functions
 */

#ifndef _WIN32 /* the C runtime has them on Windows */
int
stricmp(const char *s1, const char *s2)
{
    return strcasecmp(s1, s2);
}

int
strnicmp(const char *s1, const char *s2, size_t n)
{
    return strncasecmp(s1, s2, n);
}
#endif

#include <stdlib.h>
#include <string.h>

#ifdef __HAIKU__
#    include <OS.h>
#endif

#include <sys/stat.h>
#include <sys/time.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef _WIN32
#    include <windows.h>
#else
#    include <sys/ioctl.h>
#    include <sys/mman.h>
#    include <pwd.h>
#    include <spawn.h>
#endif

/* Block device ioctl headers */
#ifdef __linux__
#    include <linux/fs.h>
#endif
#ifdef __APPLE__
#    include <sys/disk.h>
#endif
#if defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
#    include <sys/disk.h>
#    include <sys/disklabel.h>
#endif

/* Bionic's sys/ioctl.h brings in termios' CR0 (an output flag, 0), which
 * cpu.h's cr0 (cpu_state.CR0.l) then expands into in mem.h */
#ifdef __ANDROID__
#    undef CR0
#endif



#include <86box/86box.h>
#include <86box/mem.h>
#include <86box/plat.h>
#include <86box/path.h>
#include <86box/rom.h>
#include <86box/version.h>

#define __USE_GNU 1 /* shouldn't be done, yet it is */
#include <pthread.h>

#define TMPFILE_BUFSIZE 1024 // Assumed max buffer size

/*
 * Common filesystem locations
 */

void
plat_tempfile(char *bufp, char *prefix, char *suffix)
{
    struct tm     *calendertime;
    struct timeval t;
    time_t         curtime;
    size_t         used = 0;

    if (prefix != NULL)
        used = snprintf(bufp, TMPFILE_BUFSIZE, "%s-", prefix);
    else if (TMPFILE_BUFSIZE > 0)
        bufp[0] = '\0';

    gettimeofday(&t, NULL);
    curtime      = time(NULL);
    calendertime = localtime(&curtime);

    if (used < TMPFILE_BUFSIZE) {
        snprintf(bufp + used, TMPFILE_BUFSIZE - used,
                 "%d%02d%02d-%02d%02d%02d-%03" PRId32 "%s",
                 calendertime->tm_year, calendertime->tm_mon, calendertime->tm_mday,
                 calendertime->tm_hour, calendertime->tm_min, calendertime->tm_sec,
                 (int32_t) (t.tv_usec / 1000), suffix);
    }
}
#undef TMPFILE_BUFSIZE

void
plat_get_global_data_dir(char *outbuf, const size_t len)
{
    if (len == 0)
        return;

    strncpy(outbuf, lr_data_dir(), len);

    outbuf[len - 1] = '\0';
    path_slash(outbuf);
}

void
plat_get_temp_dir(char *outbuf, uint8_t len)
{
    const char *tmpdir = getenv("TMPDIR");
#ifdef _WIN32
    if (tmpdir == NULL)
        tmpdir = getenv("TEMP");
#endif
    if (tmpdir == NULL) {
        tmpdir = "/tmp";
    }
    strncpy(outbuf, tmpdir, len);
    path_slash(outbuf);
}

#define TMP_PATH_BUFSIZE 1024

void
plat_init_rom_paths(void)
{
    char path[1024];
    snprintf(path, sizeof(path), "%sroms/", lr_data_dir());
    if (!plat_dir_check(path))
        plat_dir_create(path);
    rom_add_path(path);
}

void
plat_init_asset_paths(void)
{
    char path[1024];
    snprintf(path, sizeof(path), "%sassets/", lr_data_dir());
    asset_add_path(path);
}
#undef TMP_PATH_BUFSIZE

/*
 * Path manipulation
 */

int
path_abs(char *path)
{
#ifdef _WIN32
    if (path[0] == '\\' || (path[0] && path[1] == ':'))
        return 1;
#endif
    return path[0] == '/';
}

void
path_normalize(UNUSED(char *path))
{
    /* No-op. */
}

/*
 * Block device handling
 */

int
plat_is_block_device(const char *path)
{
#ifdef _WIN32
    (void) path;   /* physical drives are not offered as images here */
    return 0;
#else
    struct stat stats;
    if (lr_path_has_scheme(path) || stat(path, &stats) < 0)
        return 0;
#if defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__)
    /* BSD systems use character devices for disk access, not block devices */
    return S_ISCHR(stats.st_mode) ? 1 : 0;
#else
    return S_ISBLK(stats.st_mode) ? 1 : 0;
#endif
#endif
}

int64_t
plat_get_block_device_size(const char *path)
{
#ifdef __linux__
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;

    uint64_t size = 0;
    if (ioctl(fd, BLKGETSIZE64, &size) < 0) {
        close(fd);
        return -1;
    }
    close(fd);
    return (int64_t) size;

#elif defined(__APPLE__)
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;

    uint64_t block_count = 0;
    uint32_t block_size  = 0;

    if (ioctl(fd, DKIOCGETBLOCKCOUNT, &block_count) < 0) {
        close(fd);
        return -1;
    }
    if (ioctl(fd, DKIOCGETBLOCKSIZE, &block_size) < 0) {
        close(fd);
        return -1;
    }

    close(fd);
    return (int64_t) (block_count * block_size);

#elif defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;

    off_t size = 0;
    if (ioctl(fd, DIOCGMEDIASIZE, &size) < 0) {
        close(fd);
        return -1;
    }
    close(fd);
    return (int64_t) size;

#else
    /* Unsupported platform */
    (void) path;
    return -1;
#endif
}

/*
 * Memory management
 */

void *
plat_mmap(size_t size, uint8_t executable, uint8_t* large)
{
    if (large)
        *large = 0;
#ifdef _WIN32
    return VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, executable ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE);
#else
#    if defined __APPLE__ && defined MAP_JIT
    void *ret = mmap(0, size, PROT_READ | PROT_WRITE | (executable ? PROT_EXEC : 0), MAP_ANON | MAP_PRIVATE | (executable ? MAP_JIT : 0), -1, 0);
#    elif defined(PROT_MPROTECT)
    void *ret = mmap(0, size, PROT_MPROTECT(PROT_READ | PROT_WRITE | (executable ? PROT_EXEC : 0)), MAP_ANON | MAP_PRIVATE, -1, 0);
#    else
    void *ret = mmap(0, size, PROT_READ | PROT_WRITE | (executable ? PROT_EXEC : 0), MAP_ANON | MAP_PRIVATE, -1, 0);
#       ifdef MADV_HUGEPAGE
    if (ret && ret != MAP_FAILED) {
        if (large) {
            *large = !madvise(ret, size, MADV_HUGEPAGE);
        }
    }
#       endif
#    endif
    return (ret == MAP_FAILED) ? NULL : ret;
#endif
}

void
plat_munmap(void *ptr, size_t size)
{
#ifdef _WIN32
    (void) size;
    VirtualFree(ptr, 0, MEM_RELEASE);
#else
    munmap(ptr, size);
#endif
}

/*
 * Threads
 */

void
plat_set_thread_name(void *thread, const char *name)
{
#ifdef _WIN32
    (void) thread;
    (void) name;
#else
#ifdef __APPLE__
    if (thread) /* macOS pthread can only set self's name */
        return;
    char truncated[64];
#elif defined(__NetBSD__)
    char truncated[64];
#elif defined(__HAIKU__)
    if (thread) /* BeOS threads can only easily set self's name */
        return;
    char truncated[32];
#else
    char truncated[16];
#endif
    strncpy(truncated, name, sizeof(truncated) - 1);
#ifdef __APPLE__
    pthread_setname_np(truncated);
#elif defined(__NetBSD__)
    pthread_setname_np(thread ? *((pthread_t *) thread) : pthread_self(), truncated, "%s");
#elif defined(__HAIKU__)
    rename_thread(find_thread(NULL), truncated);
#elif defined(__OpenBSD__)
    pthread_set_name_np(thread ? *((pthread_t *) thread) : pthread_self(), truncated);
#else
    pthread_setname_np(thread ? *((pthread_t *) thread) : pthread_self(), truncated);
#endif
#endif
}

/*
 * Command execution
 */

int
plat_run_command(const char *cmd, const char **env, const char *title)
{
#if defined(_WIN32) || defined(__ANDROID__)
    /* No host commands from the core on Windows, nor on Android, which has
     * no terminal to run them in (and posix_spawn only from API 28) */
    (void) cmd;
    (void) env;
    (void) title;
    return 0;
#else
    /* Append environment variables to the existing environment. */
    extern char **environ;
    const char **new_env = NULL;
    if (env && env[0]) {
        int c = 0;
        while (environ[c])
            c++;
        int d = 0;
        while (env[d])
            d++;
        new_env = (const char **) malloc((c + d + 1) * sizeof(char *));
        for (c = 0; environ[c]; c++)
            new_env[c] = environ[c];
        for (d = 0; env[d]; d++) {
            if (env[d][0])
                new_env[c++] = env[d];
        }
        new_env[c] = NULL;
    }

    /* Execute command under a terminal emulator if requested. */
    int         ret;
    pid_t       pid;
    const char *args[] = {NULL, NULL, NULL, NULL, "/bin/sh", "-c", cmd, NULL};
    if (title) {
        /* Set arguments for xdg-terminal-exec. */
        if (!title[0])
            title = EMU_NAME;
        int   len       = (strlen(title) * 3) + 9;
        char *title_buf = (char *) malloc(len);
        int   c         = snprintf(title_buf, len, "--title=");
        char *title_val = &title_buf[c];
        int   bracket   = 0;
        for (int i = 0; title[i]; i++) {
            if (title[i] == '\n') {
                if (bracket)
                    title_buf[c++] = ']';
                else
                    bracket = 1;
                title_buf[c++] = ' ';
                title_buf[c++] = '[';
            } else {
                title_buf[c++] = title[i];
            }
        }
        if (bracket)
            title_buf[c++] = ']';
        title_buf[c] = '\0';
        args[1]      = title_buf;
        len          = strlen(usr_path) + 7;
        args[2]      = malloc(len);
        snprintf((char *) args[2], len, "--dir=%s", usr_path);
        args[3] = "--";

        /* Try executing terminals. */
        ret = 0;
        static const char *terminals[] = {"xdg-terminal-exec", "x-terminal-emulator", "xterm", "urxvt", "rxvt"};
        for (int i = 0; (i < (sizeof(terminals) / sizeof(terminals[0]))) && !ret; i++) {
            args[0] = terminals[i];
            ret     = !posix_spawnp(&pid, args[0], NULL, NULL, (char * const *) args, new_env ? (char * const *) new_env : (char * const *) environ);
            if (len) {
                /* Set arguments for other terminals. */
                len = 0;
                free((void *) args[2]);
                args[1] = "-T";
                args[2] = title_val;
                args[3] = "-e";
            }
        }
        free(title_buf);
    } else {
        /* Execute command directly. */
        ret = !posix_spawn(&pid, args[4], NULL, NULL, (char * const *) &args[4], new_env ? (char * const *) new_env : (char * const *) environ);
    }

    if (new_env)
        free(new_env);
    return ret;
#endif
}

#ifdef _WIN32
/* UTF-8 <-> UTF-16, as the standalone's Windows platform does them (ini.c
 * reads and writes the configuration through these on Windows) */
size_t
mbstoc16s(uint16_t dst[], const char src[], int len)
{
    if (src == NULL || len < 0)
        return 0;
    size_t ret = MultiByteToWideChar(CP_UTF8, 0, src, -1, (LPWSTR) dst, dst == NULL ? 0 : len);
    return ret ? ret : (size_t) -1;
}

size_t
c16stombs(char dst[], const uint16_t src[], int len)
{
    if (src == NULL || len < 0)
        return 0;
    size_t ret = WideCharToMultiByte(CP_UTF8, 0, (LPCWCH) src, -1, dst, dst == NULL ? 0 : len, NULL, NULL);
    return ret ? ret : (size_t) -1;
}
#endif

plat_device_vol_locked_t*
plat_lock_volumes(FILE* file)
{
    return NULL;
}

void
plat_unlock_volumes(plat_device_vol_locked_t* vol)
{
}

/* Monotonic host time, for 86Box's pacing clock (runctl.c); retro_run paces
   the core, so it only measures */
uint64_t
plat_get_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t) ts.tv_sec * 1000000000ULL + (uint64_t) ts.tv_nsec;
}

/* No UI language: RetroArch's isn't passed to 86Box */
void
plat_ui_language(char *outbuf, int len)
{
    if (len > 0)
        outbuf[0] = '\0';
}

int usb_activity = 1;
