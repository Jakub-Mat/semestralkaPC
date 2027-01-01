CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra

dama.exe: main.c board.c move.c args.c history.c board.h move.h args.h history.h
	$(CC) $(CFLAGS) main.c board.c move.c args.c history.c -o dama.exe

clean:
	rm -f dama.exe