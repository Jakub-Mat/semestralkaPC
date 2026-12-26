#ifndef MOVE_H
#define MOVE_H

#include <stdlib.h>

#include "desk.h"

#define MAX_MOVE_COUNT (MAX_BOARD_SIZE * MAX_BOARD_SIZE * 2)

/* Popisuje počáteční a cílové pole jednoho tahu. */
typedef struct {
    int from_row;
    int from_column;
    int to_row;
    int to_column;
} Move;

/* Uchovává všechny aktuálně povolené tahy. */
typedef struct {
    Move moves[MAX_MOVE_COUNT];
    int count;
} MoveList;

/* Převede zápis tahu na indexy řádků a sloupců desky. */
static int parse_move(const char *move, const GameState *state,
                      Move *parsed_move)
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
    parsed_move->from_column = move[0] - 'a';
    parsed_move->from_row = (int)row - 1;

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
    parsed_move->to_column = position[-1] - 'a';
    parsed_move->to_row = (int)row - 1;

    return 1;
}

/* Vrátí barvu kamene bez ohledu na velikost písmene. */
static char get_piece_owner(char piece)
{
    if (piece == 'w' || piece == 'W') {
        return 'w';
    }
    if (piece == 'b' || piece == 'B') {
        return 'b';
    }

    return '\0';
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

    if (get_piece_owner(state->board[from_row][from_column]) != state->player ||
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

/* Vygeneruje povolené tahy v určeném pořadí pro aktuálního hráče. */
static void generate_moves(const GameState *state, MoveList *move_list)
{
    int row;
    int column;
    int target_row;
    int target_column;
    int row_step;
    int column_step;
    int target_column_step;
    int target_index;

    move_list->count = 0;
    row = state->player == 'w' ? state->size - 1 : 0;
    row_step = state->player == 'w' ? -1 : 1;

    while (row >= 0 && row < state->size) {
        column = state->player == 'w' ? 0 : state->size - 1;
        column_step = state->player == 'w' ? 1 : -1;

        while (column >= 0 && column < state->size) {
            target_row = row + (state->player == 'w' ? 1 : -1);
            target_column = column + (state->player == 'w' ? -1 : 1);
            target_column_step = state->player == 'w' ? 2 : -2;

            for (target_index = 0; target_index < 2; target_index++) {
                if (is_valid_move(state, row, column,
                                  target_row, target_column)) {
                    move_list->moves[move_list->count].from_row = row;
                    move_list->moves[move_list->count].from_column = column;
                    move_list->moves[move_list->count].to_row = target_row;
                    move_list->moves[move_list->count].to_column =
                        target_column;
                    move_list->count++;
                }
                target_column += target_column_step;
            }

            column += column_step;
        }

        row += row_step;
    }
}

/* Zjistí, zda se zadaný tah nachází v seznamu povolených tahů. */
static int move_list_contains(const MoveList *move_list, const Move *move)
{
    int index;

    for (index = 0; index < move_list->count; index++) {
        if (move_list->moves[index].from_row == move->from_row &&
            move_list->moves[index].from_column == move->from_column &&
            move_list->moves[index].to_row == move->to_row &&
            move_list->moves[index].to_column == move->to_column) {
            return 1;
        }
    }

    return 0;
}

/* Přesune kámen na cílové pole a uvolní jeho původní pole. */
static void make_move(GameState *state, const Move *move)
{
    state->board[move->to_row][move->to_column] = state->player;
    state->board[move->from_row][move->from_column] = '.';
    state->moves_without_progress++;
}

#endif
