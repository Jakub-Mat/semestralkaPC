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
    /* Tah zadaný uživatelem získá typ braní až nalezením v seznamu tahů. */
    parsed_move->is_capture = 0;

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

    /* Prostřední pole je kámen, přes který se při braní skáče. */
    middle_row = (from_row + to_row) / 2;
    middle_column = (from_column + to_column) / 2;
    /* Braní zatím smějí provádět jen obyčejné kameny, ne dámy W/B. */
    if (state->board[from_row][from_column] != state->player ||
        get_piece_owner(state->board[middle_row][middle_column]) == '\0' ||
        get_piece_owner(state->board[middle_row][middle_column]) ==
            state->player ||
        state->board[to_row][to_column] != '.') {
        return 0;
    }

    return 1;
}

/* Ověří posun dámy po prázdné diagonále v libovolném směru. */
static int is_valid_queen_move(const GameState *state,
                               int from_row, int from_column,
                               int to_row, int to_column)
{
    int row_difference;
    int column_difference;
    int row_step;
    int column_step;
    int row;
    int column;
    char queen;

    if (from_row < 0 || from_row >= state->size ||
        from_column < 0 || from_column >= state->size ||
        to_row < 0 || to_row >= state->size ||
        to_column < 0 || to_column >= state->size) {
        return 0;
    }

    queen = state->player == 'w' ? 'W' : 'B';
    if (state->board[from_row][from_column] != queen) {
        return 0;
    }

    /* Dáma může jet jen po stejné diagonále, nikdy vodorovně ani svisle. */
    row_difference = to_row - from_row;
    column_difference = to_column - from_column;
    if (row_difference == 0 ||
        (row_difference < 0 ? -row_difference : row_difference) !=
        (column_difference < 0 ? -column_difference : column_difference)) {
        return 0;
    }
    if (state->board[to_row][to_column] != '.') {
        return 0;
    }

    /* Z cíle se musí stát prázdné pole a cesta k němu nesmí být blokovaná. */
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    row = from_row + row_step;
    column = from_column + column_step;

    /* Kontroluje každé mezilehlé pole; samotný cíl byl ověřen výše. */
    while (row != to_row) {
        if (state->board[row][column] != '.') {
            return 0;
        }
        row += row_step;
        column += column_step;
    }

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

    /* Zvolí pořadí procházení řádků podle toho, který hráč táhne. */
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

            /* Zkusí obě diagonální strany v pořadí daném hráčem. */
            for (target_index = 0; target_index < 2; target_index++) {
                if ((captures_only &&
                     is_valid_capture(state, row, column,
                                      target_row, target_column)) ||
                    (!captures_only &&
                     is_valid_move(state, row, column,
                                   target_row, target_column))) {
                    append_move(move_list, row, column,
                                target_row, target_column, captures_only);
                }
                target_column += target_column_step;
            }

            column += column_step;
        }

        row += row_step;
    }
}

/* Projde možné cílové řádky v pořadí hráče a hledá tahy jeho dam. */
static void generate_queen_moves(const GameState *state, MoveList *move_list)
{
    int from_row;
    int from_column;
    int to_row;
    int to_column;
    int distance;
    int row_step;
    int from_column_step;
    int target_column_step;
    int target_index;
    char queen;

    /* Nastaví pořadí průchodu řádků i označení dámy hráče. */
    queen = state->player == 'w' ? 'W' : 'B';
    row_step = state->player == 'w' ? -1 : 1;

    /* Vnější cyklus prochází řádky desky v pořadí hráče. */
    from_row = state->player == 'w' ? state->size - 1 : 0;
    while (from_row >= 0 && from_row < state->size) {
        from_column = state->player == 'w' ? 0 : state->size - 1;
        from_column_step = state->player == 'w' ? 1 : -1;

        /* Prostřední cyklus najde vlastní dámy v aktuálním řádku. */
        while (from_column >= 0 && from_column < state->size) {
            if (state->board[from_row][from_column] == queen) {
                /* Vnitřní cyklus zkouší cílové řádky v pořadí hráče. */
                to_row = state->player == 'w' ?
                    state->size - 1 : 0;
                while (to_row >= 0 && to_row < state->size) {
                    /* Rozdíl řádků určuje stejný posun po sloupcích. */
                    distance = to_row - from_row;
                    if (distance < 0) {
                        distance = -distance;
                    }

                    if (distance > 0) {
                        /* Bílý zkouší nejdřív vlevo, černý nejdřív vpravo. */
                        target_column_step =
                            state->player == 'w' ? -1 : 1;
                        to_column =
                            from_column + target_column_step * distance;

                        /* Pro daný řádek ověří obě diagonální cílová pole. */
                        for (target_index = 0;
                             target_index < 2;
                             target_index++) {
                            if (is_valid_queen_move(state,
                                                    from_row, from_column,
                                                    to_row, to_column)) {
                                append_move(move_list,
                                            from_row, from_column,
                                            to_row, to_column, 0);
                            }
                            target_column_step = -target_column_step;
                            to_column =
                                from_column + target_column_step * distance;
                        }
                    }

                    to_row += row_step;
                }
            }

            from_column += from_column_step;
        }

        from_row += row_step;
    }
}

/* Vynutí braní; běžné tahy hledá jen tehdy, když braní není. */
void generate_moves(const GameState *state, MoveList *move_list)
{
    /* Nejdřív se hledají braní obyčejnými kameny. */
    move_list->count = 0;
    generate_moves_at_distance(state, move_list, 2, 1);

    if (move_list->count == 0) {
        /* Bez braní se přidají běžné tahy kamenů i skluzové tahy dam. */
        generate_moves_at_distance(state, move_list, 1, 0);
        generate_queen_moves(state, move_list);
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

    /* Příznak odliší braní od skluzu dámy, který může mít stejnou délku. */
    for (index = 0; index < move_list->count; index++) {
        if (move_list->moves[index].is_capture) {
            return 1;
        }
    }

    return 0;
}

/* Provede tah; při braní odstraní přeskočený kámen a resetuje počítadlo. */
void make_move(GameState *state, const Move *move)
{
    int middle_row;
    int middle_column;
    int captured_piece;
    int promoted;
    char moving_piece;

    /* Zapamatuje značku figury, aby se při přesunu zachovala její hodnost. */
    moving_piece = state->board[move->from_row][move->from_column];
    captured_piece = 0;
    if (move->to_row - move->from_row == 2 ||
        move->to_row - move->from_row == -2) {
        /* Skok o dvě řady je braním jen tehdy, když uprostřed něco stojí. */
        middle_row = (move->from_row + move->to_row) / 2;
        middle_column = (move->from_column + move->to_column) / 2;
        captured_piece =
            get_piece_owner(state->board[middle_row][middle_column]) != '\0';
    }

    state->board[move->to_row][move->to_column] = moving_piece;
    state->board[move->from_row][move->from_column] = '.';

    /* Odstraní přeskočenou figuru, pokud šlo o braní. */
    if (captured_piece) {
        state->board[middle_row][middle_column] = '.';
    }

    /* Obyčejný kámen se mění v dámu po dosažení poslední řady. */
    promoted = 0;
    if (moving_piece == 'w' && move->to_row == state->size - 1) {
        state->board[move->to_row][move->to_column] = 'W';
        promoted = 1;
    } else if (moving_piece == 'b' && move->to_row == 0) {
        state->board[move->to_row][move->to_column] = 'B';
        promoted = 1;
    }

    /* Braní i proměna jsou pokrokem a vynulují počítadlo. */
    if (captured_piece || promoted) {
        state->moves_without_progress = 0;
    } else {
        state->moves_without_progress++;
    }
}
