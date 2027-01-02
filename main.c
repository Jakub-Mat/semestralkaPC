#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define INPUT_SIZE 256

#include "args.h"
#include "board.h"
#include "history.h"
#include "load.h"
#include "minimax.h"
#include "move.h"
#include "save.h"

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

/* Centralizuje přesné znění chyby výstupního souboru. */
static void print_output_file_error(void)
{
    printf("Invalid output file destination!\n");
}

/* Uloží historii a při neúspěchu vypíše společnou chybu. */
static int save_game_history(const History *history, const GameParams *params)
{
    if (!save_history(history, params))
    {
        print_output_file_error();
        return 0;
    }
    return 1;
}

int main(int argc, char *argv[])
{
    GameState state;
    GameParams params;
    MoveList move_list;
    History history;
    InputLines input_lines;
    Move move;
    char input[INPUT_SIZE];
    int status;
    int index;
    int input_status;
    int from_file;
    enum PlayerType player_type;
    size_t input_line_index;

    /* Načte parametry a vypíše odpovídající chybu při neplatném vstupu. */
    status = parse_args(argc, argv, &params);
    if (status != 0)
    {
        if (status == 1)
        {
            printf("Invalid player description!\n");
        }
        else if (status == 2)
        {
            printf("Invalid board size!\n");
        }
        else if (status == 3)
        {
            print_output_file_error();
        }
        else if (status == 4)
        {
            printf("Invalid input file!\n");
        }
        return status;
    }

    input_lines_init(&input_lines);
    if (params.in_file != NULL &&
        !load_game_file(params.in_file, &params, &input_lines))
    {
        printf("Invalid input file!\n");
        input_lines_free(&input_lines);
        return 4;
    }

    history_init(&history);
    input_line_index = 0;
    state.size = params.board_size;

    /* Připraví počáteční stav hry. */
    state.player = 'w';
    initialize_board(&state);
    print_board(&state);

    /* Čte a zpracovává tahy až do konce vstupu nebo příkazu quit. */
    while (1)
    {
        generate_moves(&state, &move_list);
        if (move_list.count == 0)
        {
            printf("%s wins!\n", state.player == 'w' ? "White" : "Black");
            if (params.out_file != NULL)
            {
                save_game_history(&history, &params);
            }
            break;
        }

        if (state.moves_without_progress >= 2 * state.size * state.size)
        {
            printf("Draw!\n");
            if (params.out_file != NULL)
            {
                save_game_history(&history, &params);
            }
            break;
        }

        printf("%s to move%s:\n",
               state.player == 'w' ? "White" : "Black",
               move_list_has_capture(&move_list) ? " (capture required)" : "");

        player_type = state.player == 'w' ? params.typepw : params.typepb;
        if (input_line_index >= input_lines.count &&
            player_type == MINIMAX)
        {
            move = minimax_choose_move(
                &state, state.player == 'w' ? params.depthpw : params.depthpb);
            if (move.from_row < 0)
            {
                fprintf(stderr, "Unable to allocate minimax move list.\n");
                status = EXIT_FAILURE;
                break;
            }
            printf("%c%d-%c%d\n",
                   'a' + move.from_column, move.from_row + 1,
                   'a' + move.to_column, move.to_row + 1);
        }
        else
        {
            if (input_line_index < input_lines.count)
            {
                strcpy(input, input_lines.lines[input_line_index]);
                input_line_index++;
                input_status = 1;
                from_file = 1;
            }
            else
            {
                input_status = read_input_line(input);
                from_file = 0;
            }
            if (input_status == 0)
            {
                break;
            }
            if (input_status < 0)
            {
                printf("Invalid move!\n");
                continue;
            }

            /* Sjednotí velikost písmen v zadaném příkazu. */
            for (index = 0; input[index] != '\0'; index++)
            {
                input[index] = (char)tolower((unsigned char)input[index]);
            }

            if (strcmp(input, "quit") == 0)
            {
                break;
            }

            if (strcmp(input, "save") == 0)
            {
                if (save_game_history(&history, &params))
                {
                    printf("Game history saved successfully.\n");
                }
                else if (from_file)
                {
                    status = 3;
                    break;
                }
                continue;
            }

            /* Rozparsuje a ověří tah; při úspěchu jej provede. */
            if (!parse_move(input, &state, &move) ||
                !move_list_contains(&move_list, &move))
            {
                printf("Invalid move!\n");
                if (from_file)
                {
                    status = 10;
                    break;
                }
                continue;
            }
        }

        if (!history_add_move(&history, &move))
        {
            fprintf(stderr, "Unable to save move history.\n");
            status = EXIT_FAILURE;
            break;
        }

        /* Vypíše desku po tahu a předá tah druhému hráči. */
        make_move(&state, &move);
        print_board(&state);

        state.player = state.player == 'w' ? 'b' : 'w';
    }

    history_free(&history);
    input_lines_free(&input_lines);
    return status;
}
