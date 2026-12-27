#include <stdlib.h>

#include "move.h"

/* Převede textový zápis tahu na souřadnice polí. */
int parse_move(const char *move, const GameState *state, Move *parsed_move)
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

/* Vrátí hráče, kterému kámen patří, nebo prázdnou hodnotu. */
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

/* Ověří běžný tah o jedno pole šikmo vpřed. */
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

/* Ověří skok přes soupeřův kámen na prázdné pole. */
static int is_valid_capture(const GameState *state,
                            int from_row, int from_column,
                            int to_row, int to_column)
{
    int row_difference;
    int middle_row;
    int middle_column;

    if (from_row < 0 || from_row >= state->size ||
        from_column < 0 || from_column >= state->size ||
        to_row < 0 || to_row >= state->size ||
        to_column < 0 || to_column >= state->size) {
        return 0;
    }

    row_difference = state->player == 'w' ? 2 : -2;
    if (to_row != from_row + row_difference ||
        (to_column != from_column + 2 &&
         to_column != from_column - 2)) {
        return 0;
    }

    middle_row = (from_row + to_row) / 2;
    middle_column = (from_column + to_column) / 2;
    if (get_piece_owner(state->board[from_row][from_column]) != state->player ||
        get_piece_owner(state->board[middle_row][middle_column]) == '\0' ||
        get_piece_owner(state->board[middle_row][middle_column]) ==
            state->player ||
        state->board[to_row][to_column] != '.') {
        return 0;
    }

    return 1;
}

/* Projde kameny v pořadí hráče a přidá tahy dané délky. */
static void generate_moves_at_distance(const GameState *state,
                                      MoveList *move_list,
                                      int distance, int captures_only)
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
            target_row = row +
                (state->player == 'w' ? distance : -distance);
            target_column = column +
                (state->player == 'w' ? -distance : distance);
            target_column_step = state->player == 'w' ?
                2 * distance : -2 * distance;

            for (target_index = 0; target_index < 2; target_index++) {
                if ((captures_only &&
                     is_valid_capture(state, row, column,
                                      target_row, target_column)) ||
                    (!captures_only &&
                     is_valid_move(state, row, column,
                                   target_row, target_column))) {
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

/* Vynutí braní; běžné tahy hledá jen tehdy, když braní není. */
void generate_moves(const GameState *state, MoveList *move_list)
{
    move_list->count = 0;
    generate_moves_at_distance(state, move_list, 2, 1);

    if (move_list->count == 0) {
        generate_moves_at_distance(state, move_list, 1, 0);
    }
}

/* Porovná zadaný tah se všemi tahy v seznamu. */
int move_list_contains(const MoveList *move_list, const Move *move)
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

/* Rozpozná braní podle dvouřádkového skoku. */
int move_list_has_capture(const MoveList *move_list)
{
    int index;
    int row_difference;

    for (index = 0; index < move_list->count; index++) {
        row_difference = move_list->moves[index].to_row -
            move_list->moves[index].from_row;
        if (row_difference == 2 || row_difference == -2) {
            return 1;
        }
    }

    return 0;
}

/* Provede tah; při braní odstraní přeskočený kámen a resetuje počítadlo. */
void make_move(GameState *state, const Move *move)
{
    int row_difference;
    int middle_row;
    int middle_column;

    row_difference = move->to_row - move->from_row;
    state->board[move->to_row][move->to_column] =
        state->board[move->from_row][move->from_column];
    state->board[move->from_row][move->from_column] = '.';

    if (row_difference == 2 || row_difference == -2) {
        middle_row = (move->from_row + move->to_row) / 2;
        middle_column = (move->from_column + move->to_column) / 2;
        state->board[middle_row][middle_column] = '.';
        state->moves_without_progress = 0;
    } else {
        state->moves_without_progress++;
    }
}
