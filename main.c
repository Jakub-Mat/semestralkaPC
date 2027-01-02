#include <stdio.h>
#include "args.h"
#include "board.h"
#include "game.h"
#include "history.h"
#include "load.h"

int main(int argc, char *argv[])
{
    GameState state;
    GameParams params;
    History history;
    InputLines input_lines;
    int status;

    /* Načte parametry a vypíše odpovídající chybu při neplatném vstupu. */
    status = parse_args(argc, argv, &params);
    if (status != 0)
    {
        if (status == 1)
        {
            printf("Invalid player description!\n");
        }
        else if (status == 2)
        {
            printf("Invalid board size!\n");
        }
        else if (status == 3)
        {
            game_print_output_file_error();
        }
        else if (status == 4)
        {
            printf("Invalid input file!\n");
        }
        return status;
    }

    input_lines_init(&input_lines);
    if (params.in_file != NULL &&
        !load_game_file(params.in_file, &params, &input_lines))
    {
        printf("Invalid input file!\n");
        input_lines_free(&input_lines);
        return 4;
    }

    history_init(&history);
    state.size = params.board_size;

    /* Připraví počáteční stav hry. */
    state.player = 'w';
    initialize_board(&state);
    print_board(&state);

    status = run_game(&state, &params, &input_lines, &history);

    history_free(&history);
    input_lines_free(&input_lines);
    return status;
}
