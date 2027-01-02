#ifndef MINIMAX_H
#define MINIMAX_H

#include "move.h"

/*
 * Vybere tah pro hráče na tahu prohledáním do zadané hloubky.
 * Při hloubce 0 vrátí první vygenerovaný tah. Pokud není dostupný žádný tah
 * nebo se nepodaří alokovat seznam tahů, bude from_row výsledného tahu -1.
 */
Move minimax_choose_move(const GameState *state, int depth);

#endif
