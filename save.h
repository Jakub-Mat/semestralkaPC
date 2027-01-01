#ifndef SAVE_H
#define SAVE_H

#include "history.h"

/* Zapíše historii do souboru; při chybě zápisu nebo zavření vrací 0. */
int save_history(const History *history, const char *filename);

#endif
