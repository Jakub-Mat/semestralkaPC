#ifndef MOVE_H
#define MOVE_H

#include <stdlib.h>

#include "desk.h"

/* Převede zápis tahu na indexy řádků a sloupců desky. */
static int parse_move(const char *move, const GameState *state,
                      int *from_row, int *from_column,
                      int *to_row, int *to_column)
{
    const char *position;
    char *end;
    long row;

    if (move == NULL || move[0] < 'a' || move[0] > 'z') {
        return 0;
    }

    position = move + 1;
    if (*position < '0' || *position > '9') {
        return 0;
    }

    row = strtol(position, &end, 10);
    if (*end != '-' || row < 1 || row > state->size) {
        return 0;
    }
    *from_column = move[0] - 'a';
    *from_row = (int)row - 1;

    position = end + 1;
    if (position[0] < 'a' || position[0] > 'z') {
        return 0;
    }
    position++;
    if (*position < '0' || *position > '9') {
        return 0;
    }

    row = strtol(position, &end, 10);
    if (*end != '\0' || row < 1 || row > state->size) {
        return 0;
    }
    *to_column = position[-1] - 'a';
    *to_row = (int)row - 1;

    return 1;
}

/* Ověří, že tah vede z vlastního kamene o pole šikmo vpřed. */
static int is_valid_move(const GameState *state,
                         int from_row, int from_column,
                         int to_row, int to_column)
{
    int row_difference;

    if (from_row < 0 || from_row >= state->size ||
        from_column < 0 || from_column >= state->size ||
        to_row < 0 || to_row >= state->size ||
        to_column < 0 || to_column >= state->size) {
        return 0;
    }

    if (state->board[from_row][from_column] != state->player ||
        state->board[to_row][to_column] != '.') {
        return 0;
    }

    row_difference = state->player == 'w' ? 1 : -1;
    if (to_row != from_row + row_difference ||
        (to_column != from_column + 1 &&
         to_column != from_column - 1)) {
        return 0;
    }

    return 1;
}

/* Přesune kámen na cílové pole a uvolní jeho původní pole. */
static void make_move(GameState *state,
                      int from_row, int from_column,
                      int to_row, int to_column)
{
    state->board[to_row][to_column] = state->player;
    state->board[from_row][from_column] = '.';
}

#endif
