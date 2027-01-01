#ifndef LOAD_H
#define LOAD_H

#include <stddef.h>

#include "args.h"

typedef struct {
    char **lines;
    size_t count;
    size_t capacity;
} InputLines;

void input_lines_init(InputLines *input_lines);
void input_lines_free(InputLines *input_lines);
/* Načte hlavičku a řádky hry; při neplatném obsahu nebo chybě vrací 0. */
int load_game_file(const char *filename, GameParams *params,
                   InputLines *input_lines);

#endif
