#ifndef ARGS_H
#define ARGS_H

enum PlayerType {
    HUMAN,
    MINIMAX
};

typedef struct {
    enum PlayerType typepw;
    int is_pw_set;
    enum PlayerType typepb;
    int is_pb_set;
    int depthpw;
    int depthpb;
    int board_size;
    int is_size_set;
    const char * in_file;
    const char * out_file;
} GameParams;

/** Zpracuje argumenty programu a načte parametry hry. Pokud se objeví chyba vrátí nenulový návratový kód.
 * Návratové kódy: 
 * 0 - vše v pořádku
 * 1 - popis hráče,
 * 2 - velikost
 * 3 - výstupní soubor
 * 4 - vstupní soubor
 */
int parse_args(int argc, char *argv[], GameParams *params);

/** Vrátí typ hráče a hloubku minimaxu na základě řetězce.
 * 0 - HUMAN
 * 1 - MINIMAX
 * -1 - neplatný popis hráče
 * Pokud hloubka není zadána, nastaví se na 3. Hloubka minimaxu musí být nezáporné číslo >= 0.
 */
int get_player_type(const char *type,int *depth);

#endif