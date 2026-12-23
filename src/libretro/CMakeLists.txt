#
# 86Box libretro core: the frontend, in place of src/qt or src/unix.
#

add_library(plat OBJECT
    lr_plat.c
    lr_vfs.c
    lr_sound.c
)
target_compile_definitions(plat PUBLIC _FILE_OFFSET_BITS=64)
# src/plat's modules without its joystick (SDL) and drive passthrough
add_library(plat_common OBJECT
    ../plat/cdrom_ioctl_dummy.c
    ../plat/floppy_ioctl_dummy.c
)
target_compile_definitions(plat_common PRIVATE _FILE_OFFSET_BITS=64)
if(NINTENDO_SWITCH2)
    target_sources(plat PRIVATE switch2/lr_noslirp.c switch2/lr_mman.c switch2/lr_posix.c)
elseif(ANDROID)
    # no glib for SLiRP on Android either
    target_sources(plat PRIVATE switch2/lr_noslirp.c)
endif()
# Sockets, libraries and threads the way the standalone does them on each host
if(WIN32)
    target_sources(plat_common PRIVATE ../plat/netsocket_win.c)
    target_sources(plat PRIVATE ../sdl/dynld_win.c)
    if(NOT CPPTHREADS)
        target_sources(plat_common PRIVATE ../plat/thread_win.c)
    endif()
    target_link_libraries(86Box ws2_32 winmm)
else()
    target_sources(plat_common PRIVATE ../plat/netsocket_posix.c)
    target_sources(plat PRIVATE ../sdl/dynld_posix.c)
    target_link_libraries(plat ${CMAKE_DL_LIBS})
    if(NOT CPPTHREADS)
        target_sources(plat_common PRIVATE ../plat/thread_posix.c)
    endif()
endif()

add_library(ui OBJECT
    lr_main.c
    lr_presets.c
    lr_disk.c
)

# The version RetroArch shows: upstream's version and the upstream commit this
# core is merged to (upstream.version, updated with each merge), and this
# repository's commit
file(STRINGS "${CMAKE_SOURCE_DIR}/upstream.version" LR_UPSTREAM_COMMIT LIMIT_COUNT 1)
string(SUBSTRING "${LR_UPSTREAM_COMMIT}" 0 7 LR_UPSTREAM_COMMIT)
find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short=7 HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE LR_CORE_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
endif()
set_property(SOURCE lr_main.c APPEND PROPERTY COMPILE_DEFINITIONS
    "LR_UPSTREAM_COMMIT=\"${LR_UPSTREAM_COMMIT}\"")
if(LR_CORE_COMMIT)
    set_property(SOURCE lr_main.c APPEND PROPERTY COMPILE_DEFINITIONS
        "LR_CORE_COMMIT=\"${LR_CORE_COMMIT}\"")
endif()

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)
target_link_libraries(86Box Threads::Threads m)
# shm_open (Rendition JIT) is in librt before glibc 2.34, as on the buildbot's
# Ubuntu 18.04 image
include(CheckLibraryExists)
check_library_exists(rt shm_open "" HAVE_LIBRT)
if(HAVE_LIBRT)
    target_link_libraries(86Box rt)
endif()

# Only the libretro API is exported: the emulator's own symbols stay inside the
# core, so they cannot bind to a frontend's libraries of the same names
if(NOT APPLE AND NOT WIN32)
    target_link_options(86Box PRIVATE "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/link.T" "-Wl,--no-undefined")
endif()

# The buildbot's CMake templates build the target <corename>_libretro
add_custom_target(86box_libretro DEPENDS 86Box)
