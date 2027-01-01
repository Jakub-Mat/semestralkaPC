#include <stdio.h>

#include "save.h"

int save_history(const History *history, const char *filename)
{
    FILE *file;
    size_t index;
    int success;

    if (history == NULL || filename == NULL) {
        return 0;
    }

    file = fopen(filename, "w");
    if (file == NULL) {
        return 0;
    }

    success = 1;
    for (index = 0; index < history->count; index++) {
        if (fprintf(file, "%c%d-%c%d\n",
                    'a' + history->moves[index].from_column,
                    history->moves[index].from_row + 1,
                    'a' + history->moves[index].to_column,
                    history->moves[index].to_row + 1) < 0) {
            success = 0;
            break;
        }
    }

    if (fclose(file) != 0) {
        success = 0;
    }

    return success;
}
