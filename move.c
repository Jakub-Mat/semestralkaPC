#include <stdlib.h>

#include "move.h"

/* Převede textový zápis tahu na souřadnice polí. */
int parse_move(const char *move, const GameState *state, Move *parsed_move)
{
    const char *position;
    char *end;
    long row;

    if (move == NULL || move[0] < 'a' || move[0] > 'z')
    {
        return 0;
    }

    position = move + 1;
    if (*position < '0' || *position > '9')
    {
        return 0;
    }

    row = strtol(position, &end, 10);
    if (*end != '-' || row < 1 || row > state->size)
    {
        return 0;
    }
    parsed_move->from_column = move[0] - 'a';
    parsed_move->from_row = (int)row - 1;

    position = end + 1;
    if (position[0] < 'a' || position[0] > 'z')
    {
        return 0;
    }
    position++;
    if (*position < '0' || *position > '9')
    {
        return 0;
    }

    row = strtol(position, &end, 10);
    if (*end != '\0' || row < 1 || row > state->size)
    {
        return 0;
    }
    parsed_move->to_column = position[-1] - 'a';
    parsed_move->to_row = (int)row - 1;
    /* Tah zadaný uživatelem získá typ braní až nalezením v seznamu tahů. */
    parsed_move->is_capture = 0;

    return 1;
}

/* Vrátí hráče, kterému kámen patří, nebo prázdnou hodnotu. */
static char get_piece_owner(char piece)
{
    if (piece == 'w' || piece == 'W')
    {
        return 'w';
    }
    if (piece == 'b' || piece == 'B')
    {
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
        to_column < 0 || to_column >= state->size)
    {
        return 0;
    }

    if (state->board[from_row][from_column] != state->player ||
        state->board[to_row][to_column] != '.')
    {
        return 0;
    }

    row_difference = state->player == 'w' ? 1 : -1;
    if (to_row != from_row + row_difference ||
        (to_column != from_column + 1 &&
         to_column != from_column - 1))
    {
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
        to_column < 0 || to_column >= state->size)
    {
        return 0;
    }

    row_difference = state->player == 'w' ? 2 : -2;
    if (to_row != from_row + row_difference ||
        (to_column != from_column + 2 &&
         to_column != from_column - 2))
    {
        return 0;
    }

    /* Prostřední pole je kámen, přes který se při braní skáče. */
    middle_row = (from_row + to_row) / 2;
    middle_column = (from_column + to_column) / 2;
    /* Braní zatím smějí provádět jen obyčejné kameny, ne dámy W/B. */
    if (state->board[from_row][from_column] != state->player ||
        get_piece_owner(state->board[middle_row][middle_column]) == '\0' ||
        get_piece_owner(state->board[middle_row][middle_column]) ==
            state->player ||
        state->board[to_row][to_column] != '.')
    {
        return 0;
    }

    return 1;
}

/* Ověří tah nebo braní dámy po diagonále v libovolném směru. */
static int is_valid_queen_move(const GameState *state,
                               int from_row, int from_column,
                               int to_row, int to_column,
                               int *is_capture)
{
    int row_difference;
    int column_difference;
    int row_step;
    int column_step;
    int row;
    int column;
    int pieces_on_path;
    char captured_owner;
    char queen;

    if (from_row < 0 || from_row >= state->size ||
        from_column < 0 || from_column >= state->size ||
        to_row < 0 || to_row >= state->size ||
        to_column < 0 || to_column >= state->size)
    {
        return 0;
    }

    queen = state->player == 'w' ? 'W' : 'B';
    if (state->board[from_row][from_column] != queen)
    {
        return 0;
    }

    /* Dáma může jet jen po stejné diagonále, nikdy vodorovně ani svisle. */
    row_difference = to_row - from_row;
    column_difference = to_column - from_column;
    if (row_difference == 0 ||
        (row_difference < 0 ? -row_difference : row_difference) !=
            (column_difference < 0 ? -column_difference : column_difference))
    {
        return 0;
    }
    if (state->board[to_row][to_column] != '.')
    {
        return 0;
    }

    /* Počítáme kameny na cestě. */
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    row = from_row + row_step;
    column = from_column + column_step;
    pieces_on_path = 0;
    captured_owner = '\0';
    while (row != to_row)
    {
        if (state->board[row][column] != '.')
        {
            pieces_on_path++;
            captured_owner = get_piece_owner(state->board[row][column]);
        }
        row += row_step;
        column += column_step;
    }

    if (pieces_on_path > 1 ||
        (pieces_on_path == 1 &&
         captured_owner != (state->player == 'w' ? 'b' : 'w')))
    {
        return 0;
    }

    *is_capture = pieces_on_path == 1;
    return 1;
}

/* Přidá zadaný tah na konec seznamu. */
static void append_move(MoveList *move_list,
                        int from_row, int from_column,
                        int to_row, int to_column,
                        int is_capture)
{
    Move *move;

    /* Uloží souřadnice tahu i příznak, zda jde o braní. */
    move = &move_list->moves[move_list->count];
    move->from_row = from_row;
    move->from_column = from_column;
    move->to_row = to_row;
    move->to_column = to_column;
    move->is_capture = is_capture;
    move_list->count++;
}

/* Přidá možné tahy jednoho obyčejného kamene. */
static void generate_man_moves(const GameState *state,
                               MoveList *move_list,
                               int row, int column)
{
    int target_row;
    int target_column;
    int target_column_step;
    int target_index;
    int distance;
    int captures_only;

    for (captures_only = 1; captures_only >= 0; captures_only--)
    {
        distance = captures_only ? 2 : 1;
        target_row = row +
                     (state->player == 'w' ? distance : -distance);
        target_column = column +
                        (state->player == 'w' ? -distance : distance);
        target_column_step = state->player == 'w' ? 2 * distance : -2 * distance;

        /* Zkusí obě diagonální strany v pořadí daném hráčem. */
        for (target_index = 0; target_index < 2; target_index++)
        {
            if ((captures_only &&
                 is_valid_capture(state, row, column,
                                  target_row, target_column)) ||
                (!captures_only &&
                 is_valid_move(state, row, column,
                               target_row, target_column)))
            {
                append_move(move_list, row, column,
                            target_row, target_column, captures_only);
            }
            target_column += target_column_step;
        }
    }
}

/* Přidá možné tahy jedné dámy v pořadí cílových polí hráče. */
static void generate_queen_moves(const GameState *state, MoveList *move_list,
                                 int from_row, int from_column)
{
    int to_row;
    int to_column;
    int distance;
    int row_step;
    int target_column_step;
    int target_index;

    /* Nastaví pořadí průchodu cílových řádků podle hráče. */
    row_step = state->player == 'w' ? -1 : 1;
    to_row = state->player == 'w' ? state->size - 1 : 0;
    while (to_row >= 0 && to_row < state->size)
    {
        distance = to_row - from_row;
        if (distance < 0)
        {
            distance = -distance;
        }

        if (distance > 0)
        {
            /* Bílý zkouší nejdřív vlevo, černý nejdřív vpravo. */
            target_column_step = state->player == 'w' ? -1 : 1;
            to_column = from_column + target_column_step * distance;

            /* Pro daný řádek ověří obě diagonální cílová pole. */
            for (target_index = 0; target_index < 2; target_index++)
            {
                int is_capture;

                if (is_valid_queen_move(state, from_row, from_column,
                                        to_row, to_column, &is_capture))
                {
                    append_move(move_list, from_row, from_column,
                                to_row, to_column, is_capture);
                }
                target_column_step = -target_column_step;
                to_column = from_column + target_column_step * distance;
            }
        }

        to_row += row_step;
    }
}

/* V jednom průchodu sesbírá tahy a následně uplatní prioritu braní. */
void generate_moves(const GameState *state, MoveList *move_list)
{
    int row;
    int column;
    int row_step;
    int column_step;
    int index;
    int original_count;
    int kept_count;
    int queen_captures;
    int man_captures;
    int keep_move;
    char piece;
    char queen;

    move_list->count = 0;
    row = state->player == 'w' ? state->size - 1 : 0;
    row_step = state->player == 'w' ? -1 : 1;
    queen = state->player == 'w' ? 'W' : 'B';

    while (row >= 0 && row < state->size)
    {
        column = state->player == 'w' ? 0 : state->size - 1;
        column_step = state->player == 'w' ? 1 : -1;

        while (column >= 0 && column < state->size)
        {
            piece = state->board[row][column];
            if (piece == state->player)
            {
                generate_man_moves(state, move_list, row, column);
            }
            else if (piece == queen)
            {
                generate_queen_moves(state, move_list, row, column);
            }
            column += column_step;
        }
        row += row_step;
    }

    original_count = move_list->count;
    queen_captures = 0;
    man_captures = 0;
    for (index = 0; index < original_count; index++)
    {
        if (move_list->moves[index].is_capture)
        {
            piece = state->board[move_list->moves[index].from_row]
                                [move_list->moves[index].from_column];
            if (piece == queen)
            {
                queen_captures++;
            }
            else
            {
                man_captures++;
            }
        }
    }

    /* Stabilní kompakce zachová pořadí cílových polí v každé skupině. */
    kept_count = 0;
    index = 0;
    while (index < original_count)
    {
        Move move;

        move = move_list->moves[index];
        piece = state->board[move.from_row][move.from_column];
        if (queen_captures > 0)
        {
            keep_move = move.is_capture && piece == queen;
        }
        else if (man_captures > 0)
        {
            keep_move = move.is_capture;
        }
        else
        {
            keep_move = !move.is_capture;
        }
        if (keep_move)
        {
            move_list->moves[kept_count] = move;
            kept_count++;
        }
        index++;
    }
    move_list->count = kept_count;
}

/* Porovná zadaný tah se všemi tahy v seznamu. */
int move_list_contains(const MoveList *move_list, const Move *move)
{
    int index;

    for (index = 0; index < move_list->count; index++)
    {
        if (move_list->moves[index].from_row == move->from_row &&
            move_list->moves[index].from_column == move->from_column &&
            move_list->moves[index].to_row == move->to_row &&
            move_list->moves[index].to_column == move->to_column)
        {
            return 1;
        }
    }

    return 0;
}

/* Zjistí, zda je některý z tahů označen jako braní. */
int move_list_has_capture(const MoveList *move_list)
{
    int index;

    /* Příznak odliší braní od skluzu dámy, který může mít stejnou délku. */
    for (index = 0; index < move_list->count; index++)
    {
        if (move_list->moves[index].is_capture)
        {
            return 1;
        }
    }

    return 0;
}

/* Provede tah; odstraní všechny figury na trase a resetuje počítadlo. */
void make_move(GameState *state, const Move *move)
{
    int row;
    int column;
    int row_step;
    int column_step;
    int captured_piece;
    int promoted;
    char moving_piece;

    /* Zapamatuje značku figury, aby se při přesunu zachovala její hodnost. */
    moving_piece = state->board[move->from_row][move->from_column];
    captured_piece = 0;
    row_step = move->to_row > move->from_row ? 1 : -1;
    column_step = move->to_column > move->from_column ? 1 : -1;
    row = move->from_row + row_step;
    column = move->from_column + column_step;
    while (row != move->to_row)
    {
        if (state->board[row][column] != '.')
        {
            state->board[row][column] = '.';
            captured_piece = 1;
        }
        row += row_step;
        column += column_step;
    }

    state->board[move->to_row][move->to_column] = moving_piece;
    state->board[move->from_row][move->from_column] = '.';

    /* Obyčejný kámen se mění v dámu po dosažení poslední řady. */
    promoted = 0;
    if (moving_piece == 'w' && move->to_row == state->size - 1)
    {
        state->board[move->to_row][move->to_column] = 'W';
        promoted = 1;
    }
    else if (moving_piece == 'b' && move->to_row == 0)
    {
        state->board[move->to_row][move->to_column] = 'B';
        promoted = 1;
    }

    /* Braní i proměna jsou pokrokem a vynulují počítadlo. */
    if (captured_piece || promoted)
    {
        state->moves_without_progress = 0;
    }
    else
    {
        state->moves_without_progress++;
    }
}
