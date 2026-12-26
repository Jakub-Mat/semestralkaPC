CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra

dama.exe: main.c desk.h move.h
	$(CC) $(CFLAGS) main.c -o dama.exe

clean:
	rm -f dama.exe