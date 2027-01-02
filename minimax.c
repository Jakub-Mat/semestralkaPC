#include <stdlib.h>

#include "minimax.h"

/*
 * Ohodnotí materiální převahu jako počet soupeřových kamenů minus počet
 * kamenů hráče "you". Obyčejný kámen i dáma mají stejnou hodnotu.
 */
static int count_pieces(const GameState *state, char you)
{
    int row;
    int column;
    int score;
    char piece;

    score = 0;
    for (row = 0; row < state->size; row++)
    {
        for (column = 0; column < state->size; column++)
        {
            piece = state->board[row][column];
            if (piece == 'w' || piece == 'W')
            {
                score += you == 'w' ? -1 : 1;
            }
            else if (piece == 'b' || piece == 'B')
            {
                score += you == 'b' ? -1 : 1;
            }
        }
    }

    return score;
}

/*
 * Rekurzivně ohodnotí pozici z pohledu hráče "you". Seznam tahů alokuje na
 * haldě; případné selhání alokace předá volajícímu přes success.
 */
static int evaluate_position(const GameState *state, int depth, char you, int *success)
{
    MoveList *move_list;
    GameState next_state;
    int index;
    int score;
    int best_score;
    int maximizing;

    move_list = malloc(sizeof(*move_list));
    if (move_list == NULL)
    {
        *success = 0;
        return 0;
    }

    generate_moves(state, move_list);
    /* Terminální stavy mají přednost před limitem pokroku i hloubkou hledání. */
    if (move_list->count == 0)
    {
        free(move_list);
        return state->player == you ? 1000 : -1000;
    }

    if (state->moves_without_progress >= 2 * state->size * state->size)
    {
        free(move_list);
        return 0;
    }

    if (depth == 0)
    {
        free(move_list);
        return count_pieces(state, you);
    }

    /* Hráč "you" maximalizuje výsledek, soupeř hledá jeho minimum. */
    maximizing = state->player == you;
    best_score = maximizing ? -1001 : 1001;
    for (index = 0; index < move_list->count; index++)
    {
        /* Každý možný tah se vyhodnotí na vlastní kopii herního stavu. */
        next_state = *state;
        make_move(&next_state, &move_list->moves[index]);
        next_state.player = next_state.player == 'w' ? 'b' : 'w';
        score = evaluate_position(&next_state, depth - 1, you, success);
        if (!*success)
        {
            /* Každá úroveň uvolní svůj seznam i při chybě v hlubším volání. */
            free(move_list);
            return 0;
        }

        if ((maximizing && score > best_score) ||
            (!maximizing && score < best_score))
        {
            best_score = score;
        }
    }

    free(move_list);
    return best_score;
}

/*
 * Vybere tah s nejlepším hodnocením pro hráče na tahu. Při shodném skóre
 * zůstane první vygenerovaný tah, aby bylo rozhodování deterministické.
 */
Move minimax_choose_move(const GameState *state, int depth)
{
    MoveList *move_list;
    GameState next_state;
    Move best_move;
    int index;
    int score;
    int best_score;
    int success;

    /* Neplatný tah slouží volajícímu také jako oznámení chyby alokace. */
    best_move.from_row = -1;
    best_move.from_column = -1;
    best_move.to_row = -1;
    best_move.to_column = -1;
    best_move.is_capture = 0;

    move_list = malloc(sizeof(*move_list));
    if (move_list == NULL)
    {
        return best_move;
    }

    generate_moves(state, move_list);
    if (move_list->count == 0)
    {
        free(move_list);
        return best_move;
    }

    best_move = move_list->moves[0];
    if (depth == 0)
    {
        /* Bez prohledávání vrať první tah v pořadí generátoru. */
        free(move_list);
        return best_move;
    }

    best_score = -1001;
    success = 1;
    for (index = 0; index < move_list->count; index++)
    {
        /* Vyhodnocení začíná po provedení kandidátního tahu. */
        next_state = *state;
        make_move(&next_state, &move_list->moves[index]);
        next_state.player = next_state.player == 'w' ? 'b' : 'w';
        score = evaluate_position(&next_state, depth - 1,
                                  state->player, &success);
        if (!success)
        {
            /* Nevracej zdánlivě platný tah, pokud selhalo rekurzivní hledání. */
            best_move.from_row = -1;
            best_move.from_column = -1;
            best_move.to_row = -1;
            best_move.to_column = -1;
            best_move.is_capture = 0;
            free(move_list);
            return best_move;
        }

        if (index == 0 || score > best_score)
        {
            best_score = score;
            best_move = move_list->moves[index];
        }
    }

    free(move_list);
    return best_move;
}
