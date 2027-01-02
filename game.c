#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "minimax.h"
#include "move.h"
#include "save.h"

#define INPUT_SIZE 256

enum PlayerAction
{
    PLAYER_CONTINUE,
    PLAYER_QUIT,
    PLAYER_MOVE
};

/* Načte celý řádek a zahodí jeho zbytek, pokud je příliš dlouhý. */
static int read_input_line(char input[INPUT_SIZE])
{
    int character;

    if (fgets(input, INPUT_SIZE, stdin) == NULL)
    {
        return 0;
    }

    if (strchr(input, '\n') == NULL)
    {
        character = getchar();
        if (character != EOF && character != '\n')
        {
            while (character != '\n' && character != EOF)
            {
                character = getchar();
            }
            return -1;
        }
    }

    input[strcspn(input, "\r\n")] = '\0';
    return 1;
}

/* Vrátí další řádek ze souboru; po jeho vyčerpání čte standardní vstup. */
static int read_next_input(const InputLines *input_lines, size_t *input_line_index, char input[INPUT_SIZE], int *from_file)
{
    if (*input_line_index < input_lines->count)
    {
        strcpy(input, input_lines->lines[*input_line_index]);
        (*input_line_index)++;
        *from_file = 1;
        return 1;
    }

    *from_file = 0;
    return read_input_line(input);
}

/* Centralizuje přesné znění chyby výstupního souboru. */
void game_print_output_file_error(void)
{
    printf("Invalid output file destination!\n");
}

/* Uloží historii a při neúspěchu vypíše společnou chybu. */
static int save_game_history(const History *history, const GameParams *params)
{
    if (!save_history(history, params))
    {
        game_print_output_file_error();
        return 0;
    }
    return 1;
}

/* Vybere a vypíše tah minimaxu; při chybě alokace vrátí 0. */
static int play_minimax(const GameState *state, const GameParams *params, Move *move)
{
    int depth;

    depth = state->player == 'w' ? params->depthpw : params->depthpb;
    *move = minimax_choose_move(state, depth);
    if (move->from_row < 0)
    {
        fprintf(stderr, "Unable to allocate minimax move list.\n");
        return 0;
    }

    printf("%c%d-%c%d\n",
           'a' + move->from_column, move->from_row + 1,
           'a' + move->to_column, move->to_row + 1);
    return 1;
}

/*
 * Zpracuje příkaz člověka. Vrací kód chyby hry, zatímco action určuje,
 * zda se má pokračovat, ukončit hra, nebo provést nalezený tah.
 */
static int process_human_input(char input[INPUT_SIZE],
                               const GameState *state,
                               const MoveList *move_list,
                               const GameParams *params,
                               History *history,
                               int from_file,
                               Move *move,
                               enum PlayerAction *action)
{
    int index;

    *action = PLAYER_CONTINUE;
    for (index = 0; input[index] != '\0'; index++)
    {
        input[index] = (char)tolower((unsigned char)input[index]);
    }

    if (strcmp(input, "quit") == 0)
    {
        *action = PLAYER_QUIT;
        return 0;
    }

    if (strcmp(input, "save") == 0)
    {
        if (save_game_history(history, params))
        {
            printf("Game history saved successfully.\n");
        }
        else if (from_file)
        {
            return 3;
        }
        return 0;
    }

    if (!parse_move(input, state, move) ||
        !move_list_contains(move_list, move))
    {
        printf("Invalid move!\n");
        return from_file ? 10 : 0;
    }

    *action = PLAYER_MOVE;
    return 0;
}

/* Zpracuje tahy a herní příkazy až do konce partie nebo vstupu. */
int run_game(GameState *state, const GameParams *params, const InputLines *input_lines, History *history)
{
    MoveList move_list;
    Move move;
    char input[INPUT_SIZE];
    int status;
    int input_status;
    int from_file;
    enum PlayerType player_type;
    enum PlayerAction action;
    size_t input_line_index;

    status = 0;
    input_line_index = 0;
    while (1)
    {
        generate_moves(state, &move_list);
        if (move_list.count == 0)
        {
            printf("%s wins!\n", state->player == 'w' ? "White" : "Black");
            if (params->out_file != NULL)
            {
                save_game_history(history, params);
            }
            break;
        }

        if (state->moves_without_progress >= 2 * state->size * state->size)
        {
            printf("Draw!\n");
            if (params->out_file != NULL)
            {
                save_game_history(history, params);
            }
            break;
        }

        printf("%s to move%s:\n",
               state->player == 'w' ? "White" : "Black",
               move_list_has_capture(&move_list) ? " (capture required)" : "");

        player_type = state->player == 'w' ? params->typepw : params->typepb;
        if (input_line_index >= input_lines->count &&
            player_type == MINIMAX)
        {
            if (!play_minimax(state, params, &move))
            {
                status = EXIT_FAILURE;
                break;
            }
        }
        else
        {
            input_status = read_next_input(input_lines, &input_line_index,
                                           input, &from_file);
            if (input_status == 0)
            {
                break;
            }
            if (input_status < 0)
            {
                printf("Invalid move!\n");
                continue;
            }

            status = process_human_input(input, state, &move_list, params,
                                         history, from_file, &move, &action);
            if (status != 0)
            {
                break;
            }
            if (action == PLAYER_QUIT)
            {
                break;
            }
            if (action == PLAYER_CONTINUE)
            {
                continue;
            }
        }

        if (!history_add_move(history, &move))
        {
            fprintf(stderr, "Unable to save move history.\n");
            status = EXIT_FAILURE;
            break;
        }

        /* Vypíše desku po tahu a předá tah druhému hráči. */
        make_move(state, &move);
        print_board(state);

        state->player = state->player == 'w' ? 'b' : 'w';
    }

    return status;
}
