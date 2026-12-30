cmake_minimum_required(VERSION 3.28)

include(${CMAKE_CURRENT_LIST_DIR}/tools/rp6502.cmake)

project(RPMegaFighter C CXX ASM)

add_compile_options(-g -gdwarf-4) # for rp6502-emu source-level debug

# Default to size-optimized build for embedded target unless user specified
# We can also try Release, but Minsizerel is more focused on size
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Minsizerel CACHE STRING "Choose the type of build" FORCE)
endif()

add_executable(rpmegafighter)
# Prefer size-optimized compilation for this embedded project
# target_compile_options(rpmegafighter PRIVATE -Os)

# Option to enable compile-time input test (define INPUT_TEST)
# Set this ON to compile the interactive `init_input_system_test()` into the
# `rpmegafighter` target. Default is OFF for production builds.
option(ENABLE_INPUT_TEST "Enable compilation of the input system test (define INPUT_TEST)" OFF)
if(ENABLE_INPUT_TEST)
    target_compile_definitions(rpmegafighter PRIVATE INPUT_TEST)
    message(STATUS "ENABLE_INPUT_TEST=ON — compiling input test into rpmegafighter")
else()
    message(STATUS "ENABLE_INPUT_TEST=OFF")
endif()
rp6502_asset(rpmegafighter title_screen.bin images/title_screen.bin)
rp6502_asset(rpmegafighter title_screen_pal.bin images/title_screen_pal.bin)
rp6502_asset(rpmegafighter 0x1E100 images/spaceship2.bin)
rp6502_asset(rpmegafighter 0x1E180 images/Earth.bin)
rp6502_asset(rpmegafighter 0x1E980 images/fighter.bin)
rp6502_asset(rpmegafighter 0x1E9A0 images/ebullet.bin)
rp6502_asset(rpmegafighter 0x1E9A8 images/bullet.bin)
rp6502_asset(rpmegafighter 0x1E9B0 images/sbullet.bin)
rp6502_asset(rpmegafighter 0x1EE40 images/fighter_explode.bin)
rp6502_asset(rpmegafighter 0x1EF40 images/powerup.bin)
rp6502_asset(rpmegafighter 0x1FC80 images/bomber.bin)
rp6502_asset(rpmegafighter 0x1F200 images/asteroid_L.bin)
rp6502_asset(rpmegafighter 0x1FA00 images/asteroid_M.bin)
rp6502_asset(rpmegafighter 0x1FC00 images/asteroid_S.bin)
rp6502_executable(rpmegafighter
    DATA file
    RESET file
)

rp6502_web(rpmegafighter)

# For size, at link time too: with LTO that is where the code is generated.
target_compile_options(rpmegafighter PRIVATE -Os)
target_link_options(rpmegafighter PRIVATE -Os)
target_sources(rpmegafighter PRIVATE
    src/rpmegafighter.c
    src/highscore.c
    src/hud.c
    src/fighters.c
    src/player.c
    src/bullets.c
    src/sbullets.c
    src/sound.c
    src/music.c
    src/bkgstars.c
    src/pause.c
    src/title_screen.c
    src/splash_screen.c
    src/text.c
    src/input.c
    src/screens.c
    src/random.c
    src/powerup.c
    src/bomber.c
    src/asteroids.c
    src/explosions.c
)

# Gamepad test utility
add_executable(gamepad_test)
rp6502_executable(gamepad_test
    DATA file
    RESET file
)

# For size, at link time too: with LTO that is where the code is generated.
target_compile_options(gamepad_test PRIVATE -Os)
target_link_options(gamepad_test PRIVATE -Os)
target_sources(gamepad_test PRIVATE
    src/gamepad_test.c
)
