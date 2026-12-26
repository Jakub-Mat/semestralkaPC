CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra

dama.exe: main.c board.c move.c board.h move.h
	$(CC) $(CFLAGS) main.c board.c move.c -o dama.exe

clean:
	rm -f dama.exe