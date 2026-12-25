CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra

dama.exe: main.c
	$(CC) $(CFLAGS) main.c -o dama.exe

clean:
	rm -f dama.exe