#ifndef LOAD_H
#define LOAD_H

#include "args.h"

/* Načte parametry hry ze souboru; při neplatném obsahu vrací 0. */
int load_game_params(const char *filename, GameParams *params);

#endif
