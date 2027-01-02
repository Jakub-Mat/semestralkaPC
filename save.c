#include <stdio.h>

#include "save.h"

/* Zapíše řádek hlavičky pro hráče; hloubku připojí jen u minimaxu. */
static int write_player(FILE *file, const char *name,
                        enum PlayerType type, int depth)
{
    if (type == HUMAN)
    {
        return fprintf(file, "[%s human]\n", name) >= 0;
    }
    if (type == MINIMAX)
    {
        return fprintf(file, "[%s minimax,%d]\n", name, depth) >= 0;
    }
    return 0;
}

/*
 * Přepíše cílový soubor hlavičkou partie a jejími tahy. Vrací 1 jen tehdy,
 * když se podaří všechny zápisy i zavření souboru.
 */
int save_history(const History *history, const GameParams *params)
{
    FILE *file;
    size_t index;
    int success;

    if (history == NULL || params == NULL || params->out_file == NULL)
    {
        return 0;
    }

    file = fopen(params->out_file, "w");
    if (file == NULL)
    {
        return 0;
    }

    success = write_player(file, "pw", params->typepw, params->depthpw);
    if (success)
    {
        success = write_player(file, "pb", params->typepb, params->depthpb);
    }
    if (success)
    {
        success = fprintf(file, "[size %d]\n[game]\n",
                          params->board_size) >= 0;
    }

    for (index = 0; success && index < history->count; index++)
    {
        if (fprintf(file, "%c%d-%c%d\n",
                    'a' + history->moves[index].from_column,
                    history->moves[index].from_row + 1,
                    'a' + history->moves[index].to_column,
                    history->moves[index].to_row + 1) < 0)
        {
            success = 0;
        }
    }

    if (fclose(file) != 0)
    {
        success = 0;
    }

    return success;
}
