# Compiler Flags
CC = gcc
CCFLAGS += -Wall -Wextra
LDFLAGS = -lGL -lglut
LDFLAGS_D = -lGL -lglut -DDEBUG

all: play play_d

play: chip8/chip8.c play.c
	$(CC) $(CCFLAGS) chip8/chip8.c play.c -o play $(LDFLAGS)

play_d: chip8/chip8.c play.c
	$(CC) $(CCFLAGS) chip8/chip8.c play.c -o play_d $(LDFLAGS_D)

clean:
	rm -f play play_d
