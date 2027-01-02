#include <stdlib.h>

#include "history.h"

/* Nastaví historii do prázdného stavu bez alokace paměti. */
void history_init(History *history)
{
    history->moves = NULL;
    history->count = 0;
    history->capacity = 0;
}

/*
 * Přidá tah a při zaplnění zdvojnásobí kapacitu. Při chybě nebo přetečení
 * zůstane původní historie beze změny a funkce vrátí 0.
 */
int history_add_move(History *history, const Move *move)
{
    Move *new_moves;
    size_t new_capacity;

    if (history->count == history->capacity)
    {
        if (history->capacity == 0)
        {
            new_capacity = 1;
        }
        else
        {
            if (history->capacity > ((size_t)-1) / 2)
            {
                return 0;
            }
            new_capacity = history->capacity * 2;
        }

        if (new_capacity > ((size_t)-1) / sizeof(*history->moves))
        {
            return 0;
        }

        new_moves = realloc(history->moves,
                            new_capacity * sizeof(*history->moves));
        if (new_moves == NULL)
        {
            return 0;
        }

        history->moves = new_moves;
        history->capacity = new_capacity;
    }

    history->moves[history->count] = *move;
    history->count++;
    return 1;
}

/* Uvolní pole tahů a vynuluje strukturu, aby šla znovu inicializovat. */
void history_free(History *history)
{
    free(history->moves);
    history->moves = NULL;
    history->count = 0;
    history->capacity = 0;
}
