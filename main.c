#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define INPUT_SIZE 256

#include "desk.h"
#include "move.h"

/* Načte velikost desky z argumentů programu. */
static int get_board_size(int argc, char *argv[], int *size)
{
    *size = 8;
    if (argc != 1) {
        char *end;
        long parsed_size;

        if (argc != 3 || strcmp(argv[1], "-size") != 0) {
            printf("Invalid board size!\n");
            return 2;
        }

        parsed_size = strtol(argv[2], &end, 10);
        if (*argv[2] == '\0' || *end != '\0' || parsed_size < 4 ||
            parsed_size > MAX_BOARD_SIZE || parsed_size % 2 != 0) {
            printf("Invalid board size!\n");
            return 2;
        }
        *size = (int)parsed_size;
    }

    return 0;
}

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

int main(int argc, char *argv[])
{
    GameState state;
    char input[INPUT_SIZE];
    int status;
    int from_row;
    int from_column;
    int to_row;
    int to_column;
    int index;
    int input_status;

    /* Nastaví velikost desky podle argumentů. */
    status = get_board_size(argc, argv, &state.size);
    if (status != 0) {
        return status;
    }

    /* Připraví počáteční stav hry. */
    state.player = 'w';
    initialize_board(&state);
    print_board(&state);

    /* Čte a zpracovává tahy až do konce vstupu nebo příkazu quit. */
    while (1) {
        printf("%s to move:\n", state.player == 'w' ? "White" : "Black");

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
            return EXIT_SUCCESS;
        }

        /* Rozparsuje a ověří tah; při úspěchu jej provede. */
        if (!parse_move(input, &state, &from_row, &from_column,
                        &to_row, &to_column) ||
            !is_valid_move(&state, from_row, from_column,
                           to_row, to_column)) {
            printf("Invalid move!\n");
            continue;
        }

        /* Vypíše desku po tahu a předá tah druhému hráči. */
        make_move(&state, from_row, from_column, to_row, to_column);
        print_board(&state);

        state.player = state.player == 'w' ? 'b' : 'w';
    }

    return 0;
}
