CC = gcc
CFLAGS = -ansi -pedantic -Wall -Wextra
BIN = dama.exe
OBJ = main.o board.o move.o args.o history.o save.o load.o minimax.o game.o

$(BIN): $(OBJ)
	$(CC) $^ -o $@

%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

main.o: args.h board.h game.h history.h load.h
board.o: board.h
move.o: move.h board.h
args.o: args.h board.h
history.o: history.h move.h board.h
save.o: save.h args.h history.h move.h board.h
load.o: load.h args.h board.h
minimax.o: minimax.h move.h board.h
game.o: game.h args.h board.h history.h load.h minimax.h move.h save.h

clean:
	rm -f $(BIN) $(OBJ)
