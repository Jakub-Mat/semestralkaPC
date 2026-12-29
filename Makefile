CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra

dama.exe: main.c board.c move.c args.c board.h move.h args.h
	$(CC) $(CFLAGS) main.c board.c move.c args.c -o dama.exe

clean:
	rm -f dama.exe