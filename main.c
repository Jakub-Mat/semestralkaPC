#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_BOARD_SIZE 26
#define INPUT_SIZE 256

typedef struct {
    char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
    int size;
    char player;
} GameState;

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

static void initialize_board(GameState *state)
{
    int row;
    int column;

    for (row = 0; row < state->size; row++) {
        for (column = 0; column < state->size; column++) {
            state->board[row][column] = '.';
            if ((row + column) % 2 == 0) {
                if (row < (state->size - 2) / 2) {
                    state->board[row][column] = 'w';
                } else if (row >= state->size - (state->size - 2) / 2) {
                    state->board[row][column] = 'b';
                }
            }
        }
    }
}

static void print_board(const GameState *state)
{
    int row;
    int column;

    printf("   ");
    for (column = 0; column < state->size; column++) {
        printf("%c ", 'a' + column);
    }
    printf("\n");

    for (row = state->size - 1; row >= 0; row--) {
        printf("%2d ", row + 1);
        for (column = 0; column < state->size; column++) {
            printf("%c ", state->board[row][column]);
        }
        printf("\n");
    }
}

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

    status = get_board_size(argc, argv, &state.size);
    if (status != 0) {
        return status;
    }

    state.player = 'w';
    initialize_board(&state);
    print_board(&state);

    while (1) {
        printf("%s to move:\n", state.player == 'w' ? "White" : "Black");

        if (fgets(input, INPUT_SIZE, stdin) == NULL) {
            break;
        }

        input[strcspn(input, "\r\n")] = '\0';
        for (index = 0; input[index] != '\0'; index++) {
            input[index] = (char)tolower((unsigned char)input[index]);
        }

        if (strcmp(input, "quit") == 0) {
            return EXIT_SUCCESS;
        }

        if (!parse_move(input, &state, &from_row, &from_column,
                        &to_row, &to_column) ||
            !is_valid_move(&state, from_row, from_column,
                           to_row, to_column)) {
            printf("Invalid move!\n");
            continue;
        }

        state.board[to_row][to_column] = state.player;
        state.board[from_row][from_column] = '.';
        print_board(&state);

        state.player = state.player == 'w' ? 'b' : 'w';
    }

    return 0;
}
