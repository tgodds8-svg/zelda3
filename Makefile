TARGET_EXEC:=zelda3
SRCS:=$(wildcard src/*.c snes/*.c src/keeper/*.c) third_party/gl_core/gl_core_3_1.c third_party/opus-1.3.1-stripped/opus_decoder_amalgam.c
OBJS:=$(SRCS:%.c=%.o)
PYTHON:=/usr/bin/env python3
CFLAGS:=$(if $(CFLAGS),$(CFLAGS),-O2 -Werror) -I .
CFLAGS:=${CFLAGS} $(shell sdl2-config --cflags) -DSYSTEM_VOLUME_MIXER_AVAILABLE=0

ifeq (${OS},Windows_NT)
    WINDRES:=windres
    RES:=zelda3.res
    SDLFLAGS:=-Wl,-Bstatic $(shell sdl2-config --static-libs)
else
    SDLFLAGS:=$(shell sdl2-config --libs) -lm
endif

.PHONY: all clean clean_obj clean_gen

all: $(TARGET_EXEC) zelda3_assets.dat
$(TARGET_EXEC): $(OBJS) $(RES)
	$(CC) $^ -o $@ $(LDFLAGS) $(SDLFLAGS)
%.o : %.c
	$(CC) -c $(CFLAGS) $< -o $@

$(RES): src/platform/win32/zelda3.rc
	@echo "Generating Windows resources"
	@$(WINDRES) $< -O coff -o $@

# The Keeper (step 4): zelda3_assets.dat is COMPILED from the data files
# in assets/ (dialogue.txt, overworld/*.yaml, dungeon/*.yaml) — it does
# NOT re-extract from the ROM. The old recipe ran restool.py
# --extract-from-rom on every build, which overwrites those files from
# the ROM and wipes every Keeper map/dialogue edit. First-time setup
# still needs the one-time extraction below (extract-assets), which is
# how the data files got here in the first place.
zelda3_assets.dat:
	@echo "Compiling game resources (Keeper data files, no ROM re-extract)"
	$(PYTHON) assets/restool.py

# One-time setup only: extract the vanilla data files from your own
# zelda3.sfc into assets/. NEVER run this after Keeper edits exist —
# it overwrites dialogue.txt and all overworld/dungeon YAMLs.
extract-assets:
	@echo "Extracting game resources from ROM (one-time setup only)"
	$(PYTHON) assets/restool.py --extract-from-rom

clean: clean_obj clean_gen
clean_obj:
	@$(RM) $(OBJS) $(TARGET_EXEC)
clean_gen:
	@$(RM) $(RES) zelda3_assets.dat assets/zelda3_assets.dat assets/*.txt tables/*.png assets/sprites/*.png assets/*.yaml
	@rm -rf assets/__pycache__ assets/dungeon assets/img assets/overworld assets/sound
