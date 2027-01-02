#ifndef LOAD_H
#define LOAD_H

#include <stddef.h>

#include "args.h"

/* Dynamický seznam příkazových řádků načtených za značkou [game]. */
typedef struct
{
    char **lines;
    size_t count;
    size_t capacity;
} InputLines;

/* Připraví prázdný seznam vstupních řádků. */
void input_lines_init(InputLines *input_lines);
/* Uvolní jednotlivé řádky i jejich dynamické pole a vynuluje seznam. */
void input_lines_free(InputLines *input_lines);
/*
 * Načte hlavičku a řádky po [game], přičemž přepínače mají přednost před
 * souborem. Soubor před návratem zavře; při neplatném obsahu nebo chybě vrací 0.
 */
int load_game_file(const char *filename, GameParams *params,
                   InputLines *input_lines);

#endif
