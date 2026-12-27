#ifndef MOVE_H
#define MOVE_H

#include "board.h"

#define MAX_MOVE_COUNT \
    (MAX_BOARD_SIZE * MAX_BOARD_SIZE * 2 * (MAX_BOARD_SIZE - 1))

/* Popisuje počáteční a cílové pole jednoho tahu. */
typedef struct {
    int from_row;
    int from_column;
    int to_row;
    int to_column;
    int is_capture;
} Move;

/* Uchovává všechny aktuálně povolené tahy. */
typedef struct {
    Move moves[MAX_MOVE_COUNT];
    int count;
} MoveList;

/* Převede zápis tahu na indexy řádků a sloupců desky. */
int parse_move(const char *move, const GameState *state, Move *parsed_move);
/* Vygeneruje povolené tahy v určeném pořadí pro aktuálního hráče. */
void generate_moves(const GameState *state, MoveList *move_list);
/* Zjistí, zda se zadaný tah nachází v seznamu povolených tahů. */
int move_list_contains(const MoveList *move_list, const Move *move);
/* Zjistí, zda seznam obsahuje povinné braní. */
int move_list_has_capture(const MoveList *move_list);
/* Přesune kámen na cílové pole a uvolní jeho původní pole. */
void make_move(GameState *state, const Move *move);

#endif
