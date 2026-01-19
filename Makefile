CC = gcc
CFLAGS = -Wall -Wextra -g -O2 -std=c99 -DPAL `sdl2-config --cflags` -I$(ORIGINAL_DIR)
LDFLAGS = `sdl2-config --libs` -lSDL2_mixer -lm 

# Source files from original
ORIGINAL_DIR = original

# Wrapper build files (uses original pacman.c)
WRAPPER_SOURCES = pacman.c os21_wrapper.c
WRAPPER_OBJECTS = $(WRAPPER_SOURCES:.c=.o)

# Binary data .dat files
BINARY_DAT_FILES = $(ORIGINAL_DIR)/pacman_beginning.dat \
                    $(ORIGINAL_DIR)/pacman_death.dat \
                    $(ORIGINAL_DIR)/pacman_eatghost.dat \
                    $(ORIGINAL_DIR)/pacman_intermission.dat \
                    $(ORIGINAL_DIR)/pacman_extrapac.dat \
                    $(ORIGINAL_DIR)/pacman_chomp.dat \
                    $(ORIGINAL_DIR)/pacman_eatfruit.dat \
                    $(ORIGINAL_DIR)/pacman_siren.dat \
                    $(ORIGINAL_DIR)/pacman_turn_blue.dat \
                    $(ORIGINAL_DIR)/pacman_go_home.dat \
                    $(ORIGINAL_DIR)/pacman_bitmaps.dat \
                    $(ORIGINAL_DIR)/pacman_charset.dat \
                    $(ORIGINAL_DIR)/bristol.dat

# Generated C files from .dat files
BINARY_C_FILES = $(BINARY_DAT_FILES:.dat=_dat.c)

# Object files compiled from generated C files
BINARY_OBJECTS = $(BINARY_C_FILES:.c=.o)

TARGET_WRAPPER = pacman_wrapper

all: $(TARGET_WRAPPER)

# Wrapper build (uses original pacman.c)
$(TARGET_WRAPPER): $(WRAPPER_OBJECTS) $(BINARY_OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET_WRAPPER) $(WRAPPER_OBJECTS) $(BINARY_OBJECTS) $(LDFLAGS)

# Rule to convert .dat files to .c files
%_dat.c: %.dat convert_dat.sh
	./convert_dat.sh $< $@

# Rule to compile generated C files
%_dat.o: %_dat.c
	$(CC) $(CFLAGS) -c $< -o $@

# Rule for wrapper objects
os21_wrapper.o: os21_wrapper.c os21_wrapper.h
	$(CC) $(CFLAGS) -Ioriginal -c $< -o $@

pacman.o: pacman.c pacman.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(WRAPPER_OBJECTS) $(BINARY_C_FILES) $(BINARY_OBJECTS) $(TARGET_WRAPPER)

.PHONY: all clean
