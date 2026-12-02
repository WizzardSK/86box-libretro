#
# 86Box libretro core: the frontend, in place of src/qt or src/unix.
#

add_library(plat OBJECT
    lr_plat.c
    lr_sound.c
    ../unix/dummy_cdrom_ioctl.c
    ../unix/dummy_floppy_ioctl.c
)
target_compile_definitions(plat PUBLIC _FILE_OFFSET_BITS=64)
if(NINTENDO_SWITCH2)
    target_sources(plat PRIVATE switch2/lr_noslirp.c switch2/lr_mman.c switch2/lr_posix.c)
endif()
# Sockets, libraries and threads the way the standalone does them on each host
if(WIN32)
    target_sources(plat PRIVATE ../qt/win_netsocket.c ../qt/win_dynld.c)
    if(NOT CPPTHREADS)
        target_sources(plat PRIVATE ../qt/win_thread.c)
    endif()
    target_link_libraries(86Box ws2_32 winmm)
else()
    target_sources(plat PRIVATE ../unix/unix_netsocket.c ../unix/unix_dynld.c)
    target_link_libraries(plat ${CMAKE_DL_LIBS})
    if(NOT CPPTHREADS)
        target_sources(plat PRIVATE ../unix/unix_thread.c)
    endif()
endif()

add_library(ui OBJECT
    lr_main.c
    lr_presets.c
    lr_disk.c
    ../unix/sdl_cdrom.c
)

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)
target_link_libraries(86Box Threads::Threads m)

# Only the libretro API is exported: the emulator's own symbols stay inside the
# core, so they cannot bind to a frontend's libraries of the same names
if(NOT APPLE AND NOT WIN32)
    target_link_options(86Box PRIVATE "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/link.T" "-Wl,--no-undefined")
endif()

# The buildbot's CMake templates build the target <corename>_libretro
add_custom_target(86box_libretro DEPENDS 86Box)
