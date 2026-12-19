CC ?= cc
CORE = ../android/app/src/main/cpp
MODS = sdl2 SDL2_mixer

guillem: main.c $(CORE)/n64port.c $(CORE)/game.h $(CORE)/level.h $(CORE)/assets.h jni.h font.h
	$(CC) -O2 -ffast-math -w -std=gnu99 -I. -I$(CORE) $$(pkg-config --cflags $(MODS)) -o $@ main.c $(CORE)/n64port.c $$(pkg-config --libs $(MODS)) -lm

clean:
	rm -f guillem
