#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define INPUT_SIZE 256

#include "args.h"
#include "board.h"
#include "history.h"
#include "load.h"
#include "move.h"
#include "save.h"

/* Načte celý řádek a zahodí jeho zbytek, pokud je příliš dlouhý. */
static int read_input_line(char input[INPUT_SIZE])
{
    int character;

    if (fgets(input, INPUT_SIZE, stdin) == NULL) {
        return 0;
    }

    if (strchr(input, '\n') == NULL) {
        character = getchar();
        if (character != EOF && character != '\n') {
            while (character != '\n' && character != EOF) {
                character = getchar();
            }
            return -1;
        }
    }

    input[strcspn(input, "\r\n")] = '\0';
    return 1;
}

static void print_output_file_error(void)
{
    printf("Invalid output file destination!\n");
}

static int save_game_history(const History *history, const GameParams *params)
{
    if (!save_history(history, params)) {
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
    Move move;
    char input[INPUT_SIZE];
    int status;
    int index;
    int input_status;

    /* Načte parametry a vypíše odpovídající chybu při neplatném vstupu. */
    status = parse_args(argc, argv, &params);
    if (status != 0) {
        if (status == 1) {
            printf("Invalid player description!\n");
        } else if (status == 2) {
            printf("Invalid board size!\n");
        } else if (status == 3) {
            print_output_file_error();
        } else if (status == 4) {
            printf("Invalid input file!\n");
        }
        return status;
    }

    if (params.in_file != NULL &&
        !load_game_params(params.in_file, &params)) {
        printf("Invalid input file!\n");
        return 4;
    }

    history_init(&history);
    state.size = params.board_size;

    /* Připraví počáteční stav hry. */
    state.player = 'w';
    initialize_board(&state);
    print_board(&state);

    /* Čte a zpracovává tahy až do konce vstupu nebo příkazu quit. */
    while (1) {
        generate_moves(&state, &move_list);
        if (move_list.count == 0) {
            printf("%s wins!\n", state.player == 'w' ? "White" : "Black");
            if (params.out_file != NULL) {
                save_game_history(&history, &params);
            }
            break;
        }

        if (state.moves_without_progress >= 2 * state.size * state.size) {
            printf("Draw!\n");
            if (params.out_file != NULL) {
                save_game_history(&history, &params);
            }
            break;
        }

        printf("%s to move%s:\n",
               state.player == 'w' ? "White" : "Black",
               move_list_has_capture(&move_list) ?
                   " (capture required)" : "");

        input_status = read_input_line(input);
        if (input_status == 0) {
            break;
        }
        if (input_status < 0) {
            printf("Invalid move!\n");
            continue;
        }

        /* Sjednotí velikost písmen v zadaném příkazu. */
        for (index = 0; input[index] != '\0'; index++) {
            input[index] = (char)tolower((unsigned char)input[index]);
        }

        if (strcmp(input, "quit") == 0) {
            break;
        }

        if (strcmp(input, "save") == 0) {
            if (save_game_history(&history, &params)) {
                printf("Game history saved successfully.\n");
            }
            continue;
        }

        /* Rozparsuje a ověří tah; při úspěchu jej provede. */
        if (!parse_move(input, &state, &move) ||
            !move_list_contains(&move_list, &move)) {
            printf("Invalid move!\n");
            continue;
        }

        if (!history_add_move(&history, &move)) {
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
    return status;
}
