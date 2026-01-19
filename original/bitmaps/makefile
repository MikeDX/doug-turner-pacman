all:    convert.out ../pacman_bitmaps.dat ../pacman_charset.dat

clean:
	convert.out bitmaps.dat charset.dat

convert.out: convert.c bitmaps.h chars.h
	gcc -o convert.out convert.c

../pacman_bitmaps.dat: bitmaps.dat
	cp bitmaps.dat ../pacman_bitmaps.dat

../pacman_charset.dat: charset.dat
	cp charset.dat ../pacman_charset.dat

charset.dat bitmaps.dat: convert.out
	convert.out
