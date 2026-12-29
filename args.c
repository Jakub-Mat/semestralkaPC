#include "args.h"
#include "board.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Převede a ověří velikost hrací desky. */
static int parse_board_size(const char *value, int *board_size)
{
    char *end;
    long parsed_size;

    errno = 0;
    parsed_size = strtol(value, &end, 10);
    if (value[0] == '\0' || errno == ERANGE || *end != '\0' ||
        parsed_size < 4 || parsed_size > MAX_BOARD_SIZE ||
        parsed_size % 2 != 0)
    {
        return 0;
    }

    *board_size = (int)parsed_size;
    return 1;
}

int get_player_type(const char *type, int *depth)
{
    const char *comma;
    size_t player_name_length;
    enum PlayerType player_type;
    char *end;
    long parsed_depth;

    /* Bez zadané hloubky se použije výchozí hodnota. */
    if (depth != NULL)
    {
        *depth = 3;
    }
    if (type == NULL || depth == NULL)
    {
        return -1;
    }

    /* Čárka odděluje jméno hráče od volitelné hloubky. */
    comma = strchr(type, ',');
    player_name_length = comma == NULL ? strlen(type) : (size_t)(comma - type);

    /* Ověří celý název, aby neprošly například „mini“ nebo „humanx“. */
    if (player_name_length == sizeof("human") - 1 &&
        strncmp(type, "human", player_name_length) == 0)
    {
        player_type = HUMAN;
    }
    else if (player_name_length == sizeof("minimax") - 1 &&
             strncmp(type, "minimax", player_name_length) == 0)
    {
        player_type = MINIMAX;
    }
    else
    {
        return -1;
    }

    if (comma != NULL)
    {
        /* Hloubka musí začínat číslicí a nesmí obsahovat další znaky. */
        if (!isdigit((unsigned char)comma[1]))
        {
            return -1;
        }

        errno = 0;
        parsed_depth = strtol(comma + 1, &end, 10);
        /* Ověří přetečení i to, že strtol zpracoval celý řetězec. */
        if (errno == ERANGE || *end != '\0' || parsed_depth > INT_MAX)
        {
            return -1;
        }
        *depth = (int)parsed_depth;
    }

    return player_type;
}

/* Zpracuje přepínače a ověří případné vstupní a výstupní soubory. */
int parse_args(int argc, char *argv[], GameParams *params)
{
    int index;
    int player_type;
    FILE *file;
    const char *option;
    const char *value;

    if (params == NULL)
    {
        return 1;
    }

    params->typepw = HUMAN;
    params->is_pw_set = 0;
    params->typepb = HUMAN;
    params->is_pb_set = 0;
    params->depthpw = 3;
    params->depthpb = 3;
    params->board_size = 8;
    params->is_size_set = 0;
    params->in_file = NULL;
    params->out_file = NULL;

    if (argv == NULL || argc < 1)
    {
        return 1;
    }

    /* Každý přepínač musí mít následující argument jako svou hodnotu. */
    for (index = 1; index < argc; index += 2)
    {
        option = argv[index];
        if (index + 1 >= argc)
        {
            if (strcmp(option, "-size") == 0)
            {
                return 2;
            }
            if (strcmp(option, "-o") == 0)
            {
                return 3;
            }
            if (strcmp(option, "-i") == 0)
            {
                return 4;
            }
            return 1;
        }

        value = argv[index + 1];
        if (strcmp(option, "-pw") == 0)
        {
            player_type = get_player_type(value, &params->depthpw);
            if (player_type < 0)
            {
                return 1;
            }
            params->typepw = (enum PlayerType)player_type;
            params->is_pw_set = 1;
        }
        else if (strcmp(option, "-pb") == 0)
        {
            player_type = get_player_type(value, &params->depthpb);
            if (player_type < 0)
            {
                return 1;
            }
            params->typepb = (enum PlayerType)player_type;
            params->is_pb_set = 1;
        }
        else if (strcmp(option, "-size") == 0)
        {
            if (!parse_board_size(value, &params->board_size))
            {
                return 2;
            }
            params->is_size_set = 1;
        }
        else if (strcmp(option, "-i") == 0)
        {
            params->in_file = value;
        }
        else if (strcmp(option, "-o") == 0)
        {
            params->out_file = value;
        }
        else
        {
            return 1;
        }
    }

    if (params->in_file != NULL)
    {
        file = fopen(params->in_file, "r");
        if (file == NULL)
        {
            return 4;
        }
        if (fclose(file) != 0)
        {
            return 4;
        }
    }

    if (params->out_file != NULL)
    {
        file = fopen(params->out_file, "a");
        if (file == NULL)
        {
            return 3;
        }
        if (fclose(file) != 0)
        {
            return 3;
        }
    }

    return 0;
}

