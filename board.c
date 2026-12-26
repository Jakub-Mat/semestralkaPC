#include <stdio.h>

#include "board.h"

void initialize_board(GameState *state)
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

void print_board(const GameState *state)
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
