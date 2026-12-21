#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BOARD_SIZE 26

int main(int argc, char *argv[])
{
    char board[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
    int size = 8;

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
        size = (int)parsed_size;
    }

    for (int row = 0; row < size; row++) {
        for (int column = 0; column < size; column++) {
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

    printf("   ");
    for (int column = 0; column < size; column++) {
        printf("%c ", 'a' + column);
    }
    printf("\n");

    for (int row = size - 1; row >= 0; row--) {
        printf("%2d ", row + 1);
        for (int column = 0; column < size; column++) {
            printf("%c ", board[row][column]);
        }
        printf("\n");
    }

    return 0;
}
