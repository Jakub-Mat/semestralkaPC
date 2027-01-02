#ifndef BOARD_H
#define BOARD_H

#define MAX_BOARD_SIZE 26

/* Uchovává desku, její velikost, hráče na tahu a počet tahů bez pokroku. */
typedef struct
{
    char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
    int size;
    char player;
    int moves_without_progress;
} GameState;

/* Vyplní desku prázdnými poli a rozmístí počáteční kameny. */
void initialize_board(GameState *state);

/* Vypíše sloupce a řádky desky v orientaci pro hráče. */
void print_board(const GameState *state);

#endif
