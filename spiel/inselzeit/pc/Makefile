# PC-Testlauf (ohne Fenster): erzeugt Bildschirmfotos aus einem Skript.
SRC = ../source/data.c ../source/fishing.c ../source/game.c ../source/gfx.c ../source/main.c \
      ../source/save.c ../source/sfx.c ../source/ui.c ../source/world.c plat_pc.c
inselzeit_pc: $(SRC) ../source/*.h
	gcc -O2 -g -std=gnu11 -Wall -Wno-format-truncation -I../source $(SRC) -lm -o $@
clean:
	rm -f inselzeit_pc
