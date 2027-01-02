CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra

dama.exe: main.c board.c move.c args.c history.c save.c load.c minimax.c game.c board.h move.h args.h history.h save.h load.h minimax.h game.h
	$(CC) $(CFLAGS) main.c board.c move.c args.c history.c save.c load.c minimax.c game.c -o dama.exe

clean:
	rm -f dama.exe