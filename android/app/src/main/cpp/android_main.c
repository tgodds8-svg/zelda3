// android_main.c — Android entry point for The Keeper (zelda3 engine).
//
// SDL's Android Java code (SDLActivity) loads libSDL2.so, then libmain.so,
// and calls SDL_main() on the SDL thread. We point the process at the app's
// internal files dir — where the launcher put zelda3.sfc, zelda3_assets.bps
// and zelda3.ini — and hand off to the upstream main() in src/main.c.
//
// Upstream main() never returns while the game runs; when Android kills the
// process the game just stops. Progress is saved separately (the launcher
// and GameActivity inject the engine's Shift+F1 save-state shortcut, and
// zelda3.ini sets Autosave=1 so slot 0 reloads on the next launch).
#include <sys/stat.h>
#include <unistd.h>

#include <SDL.h>
#include <SDL_system.h>

// Upstream entry point (src/main.c). It is a plain main(), not SDL_main:
// main.c does `#undef main` so SDL's main-rename never touches it.
int main(int argc, char **argv);

int SDL_main(int argc, char *argv[]) {
  const char *files_dir = SDL_AndroidGetInternalStoragePath();
  if (files_dir != NULL && files_dir[0] != '\0') {
    chdir(files_dir);
  }
  // The engine reads/writes saves/sram.dat relative to the working dir.
  mkdir("saves", 0755);
  // SDL on Android calls SDL_main with no arguments (argc=1,
  // argv={"app_process"}), and upstream main() only loads the ROM from
  // its command line — so without this the engine runs with no ROM
  // loaded at all: the game loop runs and draws frames, but there is
  // nothing to draw, which is the black screen. Hand it the ROM the
  // launcher installed in this directory. (main() also falls back to
  // "zelda3.sfc" in the working directory if no ROM is passed, so
  // either layer alone is enough; both are kept on purpose.)
  char *args[2];
  args[0] = (argc > 0 && argv != NULL && argv[0] != NULL) ? argv[0] : (char *)"zelda3";
  args[1] = (char *)"zelda3.sfc";
  return main(2, args);
}
