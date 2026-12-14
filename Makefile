# n-gon C port
CC      ?= gcc
CFLAGS  += -std=c99 -O2 -Wall -Wextra -Wno-unused-parameter -Werror=implicit-function-declaration -Werror=implicit-int
LDLIBS  += -lm

CORE    = src/jsmath.c src/storage.c src/zenith.c src/matter.c src/engine.c src/physics.c src/player.c src/level.c src/simulation.c src/bullet.c src/tech.c src/mob.c src/spawn.c src/powerup.c src/lore.c src/canvas.c src/ui_logic.c src/sight.c src/sound.c src/image.c src/images_gen.c src/index.c src/jssort.c src/tech_kw_gen.c

SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null)

.PHONY: all game headless test clean

all:
ifneq ($(SDL_LIBS),)
	$(MAKE) game
else
	@echo "SDL2 not found — building headless test only."
	@echo "Install SDL2 (apt: libsdl2-dev / brew: sdl2) then 'make game'."
	$(MAKE) headless
endif

game: ngon
# every #include'd file is a prerequisite (turn 482: an edit to tech_desc_gen.c, #included by tech.c, or to a header rebuilt nothing);
# the recipes compile only the real units
INCLUDED := $(wildcard src/*.h) src/tech_desc_gen.c
ngon: $(CORE) src/render_common.c src/render_sdl.c src/main.c $(INCLUDED)
	$(CC) $(CFLAGS) -DNGON_URL_FETCH -pthread $(SDL_CFLAGS) -o $@ $(filter-out $(INCLUDED),$^) $(SDL_LIBS) $(LDLIBS)   # the URL images: `curl` in a background thread (turn 435)

# Windows from Linux (turn 439): mingw-w64 and SDL2's mingw development package (SDL2-devel-2.x-mingw.tar.gz from libsdl-org's
# releases); SDL2W points at its x86_64-w64-mingw32 folder. Put SDL2.dll beside ngon.exe.
SDL2W ?= /tmp/sdlw/SDL2-2.30.9/x86_64-w64-mingw32
ngon.exe: $(CORE) src/render_common.c src/render_sdl.c src/main.c $(INCLUDED)
	x86_64-w64-mingw32-gcc $(CFLAGS) -DNGON_URL_FETCH -DSDL_MAIN_HANDLED -I$(SDL2W)/include -I$(SDL2W)/include/SDL2 -o $@ $(filter-out $(INCLUDED),$^) -L$(SDL2W)/lib -lSDL2 -lm -static-libgcc -Wl,-Bstatic -lpthread -Wl,-Bdynamic

headless: ngon_headless
# headers are prerequisites too: without them a header-only edit left a STALE
# binary ("Nothing to be done") — found turn 136, when a broken TechDef layout
# built "clean" because nothing recompiled.
ngon_headless: $(CORE) src/headless_test.c $(INCLUDED)
	$(CC) $(CFLAGS) -o $@ $(filter-out $(INCLUDED),$^) $(LDLIBS)

test: ngon_headless
	./ngon_headless

clean:
	rm -f ngon ngon_headless
