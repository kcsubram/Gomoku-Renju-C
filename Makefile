CC = gcc
CFLAGS = -Wall -Wextra -std=c99

all: gomoku renju replay

gomoku: gomoku.o game.o board.o io.o
	$(CC) $(CFLAGS) -o gomoku gomoku.o game.o board.o io.o

renju: renju.o game.o board.o io.o
	$(CC) $(CFLAGS) -o renju renju.o game.o board.o io.o

replay: replay.o game.o board.o io.o
	$(CC) $(CFLAGS) -o replay replay.o game.o board.o io.o

gomoku.o: gomoku.c game.h board.h io.h
	$(CC) $(CFLAGS) -c gomoku.c

renju.o: renju.c game.h board.h io.h
	$(CC) $(CFLAGS) -c renju.c

replay.o: replay.c game.h board.h io.h
	$(CC) $(CFLAGS) -c replay.c

game.o: game.c game.h board.h io.h
	$(CC) $(CFLAGS) -c game.c

board.o: board.c board.h
	$(CC) $(CFLAGS) -c board.c

io.o: io.c io.h game.h board.h
	$(CC) $(CFLAGS) -c io.c

clean:
	rm -f *.o gomoku renju replay

.PHONY: all clean
