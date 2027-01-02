#ifndef HISTORY_H
#define HISTORY_H

#include <stddef.h>

#include "move.h"

/* Uchovává dynamické pole všech provedených tahů. */
typedef struct
{
    Move *moves;
    size_t count;
    size_t capacity;
} History;

/* Inicializuje prázdnou historii tahů. */
void history_init(History *history);
/* Přidá tah do historie; při chybě alokace vrací 0. */
int history_add_move(History *history, const Move *move);
/* Uvolní paměť historie tahů. */
void history_free(History *history);

#endif
