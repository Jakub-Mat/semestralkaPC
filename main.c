#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BOARD_SIZE 26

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

static void initialize_board(char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE], int size)
{
    int row;
    int column;

    for (row = 0; row < size; row++) {
        for (column = 0; column < size; column++) {
            board[row][column] = '.';
            if ((row + column) % 2 == 0) {
                if (row < (size - 2) / 2) {
                    board[row][column] = 'w';
                } else if (row >= size - (size - 2) / 2) {
                    board[row][column] = 'b';
                }
            }
        }
    }
}

static void print_board(char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE], int size)
{
    int row;
    int column;

    printf("   ");
    for (column = 0; column < size; column++) {
        printf("%c ", 'a' + column);
    }
    printf("\n");

    for (row = size - 1; row >= 0; row--) {
        printf("%2d ", row + 1);
        for (column = 0; column < size; column++) {
            printf("%c ", board[row][column]);
        }
        printf("\n");
    }
}

int main(int argc, char *argv[])
{
    char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
    int size;
    int status;

    status = get_board_size(argc, argv, &size);
    if (status != 0) {
        return status;
    }

    initialize_board(board, size);
    print_board(board, size);

    return 0;
}
