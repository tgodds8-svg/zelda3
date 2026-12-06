# CMakeLists.txt — builds the zelda3 engine + Keeper code as libmain.so.
#
# The SDL2 Java side (SDLActivity) loads two libraries, in order:
#   "SDL2"  — built here from the SDL 2.32.10 release tarball (add_subdirectory)
#   "main"  — this library. SDL calls SDL_main() (android_main.c), which
#             chdirs to the app's internal files dir and calls upstream main().
#
# SDL2_DIR must point at an extracted SDL2-2.32.10 tree; Gradle passes it
# with -DSDL2_DIR=... (see ../build.gradle.kts). CI downloads the tarball
# from github.com/libsdl-org/SDL (see .github/workflows/android.yml).
cmake_minimum_required(VERSION 3.22)
project(keeper-main C)

if(NOT DEFINED SDL2_DIR)
  message(FATAL_ERROR "SDL2_DIR is not set — pass -DSDL2_DIR=<path to SDL2-2.32.10>")
endif()
if(NOT EXISTS "${SDL2_DIR}/android-project/app/src/main/java/org/libsdl/app/SDLActivity.java")
  message(FATAL_ERROR "SDL2_DIR looks wrong: no SDLActivity.java under ${SDL2_DIR}/android-project")
endif()

# Shared SDL2 only; we do not need the static lib or the test suite.
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(${SDL2_DIR} ${CMAKE_BINARY_DIR}/SDL2)

# Repo root is five levels up from android/app/src/main/cpp.
set(KEEPER_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../..)

# Same source set as the top-level Makefile (which globs src/*.c, snes/*.c
# and src/keeper/*.c explicitly — the glob misses subdirs, so keeper is
# listed separately there too).
file(GLOB ENGINE_SOURCES
  ${KEEPER_ROOT}/src/*.c
  ${KEEPER_ROOT}/snes/*.c
  ${KEEPER_ROOT}/src/keeper/*.c
)

add_library(main SHARED
  ${ENGINE_SOURCES}
  ${KEEPER_ROOT}/third_party/gl_core/gl_core_3_1.c
  ${KEEPER_ROOT}/third_party/opus-1.3.1-stripped/opus_decoder_amalgam.c
  android_main.c
)

target_include_directories(main PRIVATE
  ${KEEPER_ROOT}
  ${KEEPER_ROOT}/src
  ${KEEPER_ROOT}/third_party/opus-1.3.1-stripped
  ${KEEPER_ROOT}/third_party/gl_core
)

# Matches the Makefile: no system volume mixer on this platform.
# Also bake the short git hash into the native code so keeper_boot.log
# (and libmain.so) name the exact commit that is running. In CI the
# checkout is a full git repo; anywhere else this falls back to "unknown"
# and src/main.c's #ifndef default covers a missing definition entirely.
execute_process(COMMAND git rev-parse --short HEAD
  WORKING_DIRECTORY ${KEEPER_ROOT} OUTPUT_VARIABLE KEEPER_COMMIT
  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT KEEPER_COMMIT)
  set(KEEPER_COMMIT "unknown")
endif()
target_compile_definitions(main PRIVATE
  SYSTEM_VOLUME_MIXER_AVAILABLE=0
  KEEPER_COMMIT="${KEEPER_COMMIT}"
)

target_compile_options(main PRIVATE -O2)

target_link_libraries(main PRIVATE
  SDL2::SDL2
  log
  m
)
