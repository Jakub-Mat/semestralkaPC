#ifndef GAME_H
#define GAME_H

#include "args.h"
#include "board.h"
#include "history.h"
#include "load.h"

/* Vypíše společnou chybovou hlášku pro cíl výstupního souboru. */
void game_print_output_file_error(void);

/*
 * Spustí hru; zachovává návratové kódy 3 a 10 pro chyby ze vstupního souboru
 * a vrací nenulový kód také při selhání alokace.
 */
int run_game(GameState *state, const GameParams *params,
             const InputLines *input_lines, History *history);

#endif
