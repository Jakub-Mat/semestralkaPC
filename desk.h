#ifndef DESK_H
#define DESK_H

#include <stdio.h>

#define MAX_BOARD_SIZE 26

/* Uchovává desku, její velikost, hráče na tahu a počet tahů bez pokroku. */
typedef struct {
    char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
    int size;
    char player;
    int moves_without_progress;
} GameState;

/* Vyplní desku prázdnými poli a rozmístí počáteční kameny. */
static void initialize_board(GameState *state)
{
    int row;
    int column;

    state->moves_without_progress = 0;

    for (row = 0; row < state->size; row++) {
        for (column = 0; column < state->size; column++) {
            state->board[row][column] = '.';
            if ((row + column) % 2 == 0) {
                if (row < (state->size - 2) / 2) {
                    state->board[row][column] = 'w';
                } else if (row >= state->size - (state->size - 2) / 2) {
                    state->board[row][column] = 'b';
                }
            }
        }
    }
}

/* Vypíše sloupce a řádky desky v orientaci pro hráče. */
static void print_board(const GameState *state)
{
    int row;
    int column;

    printf("   ");
    for (column = 0; column < state->size; column++) {
        printf("%c ", 'a' + column);
    }
    printf("\n");

    for (row = state->size - 1; row >= 0; row--) {
        printf("%2d ", row + 1);
        for (column = 0; column < state->size; column++) {
            printf("%c ", state->board[row][column]);
        }
        printf("\n");
    }
}

#endif
