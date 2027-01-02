#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board.h"
#include "load.h"

#define HEADER_LINE_SIZE 256

/* Nastaví seznam řádků do prázdného stavu. */
void input_lines_init(InputLines *input_lines)
{
    input_lines->lines = NULL;
    input_lines->count = 0;
    input_lines->capacity = 0;
}

/* Uvolní kopie řádků i pole ukazatelů a vynuluje seznam. */
void input_lines_free(InputLines *input_lines)
{
    size_t index;

    for (index = 0; index < input_lines->count; index++)
    {
        free(input_lines->lines[index]);
    }
    free(input_lines->lines);
    input_lines_init(input_lines);
}

/*
 * Zkopíruje jeden příkaz do seznamu, jehož kapacita se při zaplnění zdvojnásobí.
 * Při přetečení nebo chybě alokace vrací 0.
 */
static int input_lines_add(InputLines *input_lines, const char *line)
{
    char **new_lines;
    char *line_copy;
    size_t new_capacity;
    size_t line_length;

    if (input_lines->count == input_lines->capacity)
    {
        if (input_lines->capacity == 0)
        {
            new_capacity = 1;
        }
        else
        {
            if (input_lines->capacity > ((size_t)-1) / 2)
            {
                return 0;
            }
            new_capacity = input_lines->capacity * 2;
        }
        if (new_capacity > ((size_t)-1) / sizeof(*input_lines->lines))
        {
            return 0;
        }

        new_lines = realloc(input_lines->lines,
                            new_capacity * sizeof(*input_lines->lines));
        if (new_lines == NULL)
        {
            return 0;
        }
        input_lines->lines = new_lines;
        input_lines->capacity = new_capacity;
    }

    line_length = strlen(line);
    if (line_length == ((size_t)-1))
    {
        return 0;
    }
    line_copy = malloc(line_length + 1);
    if (line_copy == NULL)
    {
        return 0;
    }
    strcpy(line_copy, line);
    input_lines->lines[input_lines->count] = line_copy;
    input_lines->count++;
    return 1;
}

/*
 * Ověří hlavičku hráče a získá jeho typ i hloubku přes společný parser
 * parametrů příkazové řádky.
 */
static int parse_player_setting(char *line, const char *prefix,
                                enum PlayerType *type, int *depth)
{
    size_t line_length;
    size_t prefix_length;
    int parsed_type;

    line_length = strlen(line);
    prefix_length = strlen(prefix);
    if (line_length <= prefix_length + 1 ||
        line[line_length - 1] != ']')
    {
        return 0;
    }

    line[line_length - 1] = '\0';
    parsed_type = get_player_type(line + prefix_length, depth);
    if (parsed_type < 0)
    {
        return 0;
    }

    *type = (enum PlayerType)parsed_type;
    return 1;
}

/* Ověří velikost stejnými limity jako přepínač -size. */
static int parse_size_setting(char *line, int *board_size)
{
    char *end;
    long parsed_size;
    const char *value;
    size_t line_length;

    line_length = strlen(line);
    if (line_length <= sizeof("[size ") - 1 + 1 ||
        line[line_length - 1] != ']')
    {
        return 0;
    }

    line[line_length - 1] = '\0';
    value = line + sizeof("[size ") - 1;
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

/*
 * Načte hlavičku před [game] a uloží následující neprázdné řádky do seznamu.
 * Parametry se upraví až po úspěšném načtení; soubor se zavře před návratem,
 * takže vstupní a výstupní cesta mohou být stejné.
 */
int load_game_file(const char *filename, GameParams *params,
                   InputLines *input_lines)
{
    FILE *file;
    GameParams loaded_params;
    InputLines loaded_lines;
    char line[HEADER_LINE_SIZE];
    int success;
    int character;
    int in_game;

    if (filename == NULL || params == NULL || input_lines == NULL)
    {
        return 0;
    }

    file = fopen(filename, "r");
    if (file == NULL)
    {
        return 0;
    }

    input_lines_init(&loaded_lines);
    loaded_params = *params;
    success = 1;
    in_game = 0;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (strchr(line, '\n') == NULL)
        {
            character = fgetc(file);
            if (character != EOF)
            {
                success = 0;
                break;
            }
        }

        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0')
        {
            continue;
        }
        if (strcmp(line, "[game]") == 0)
        {
            in_game = 1;
            continue;
        }

        if (in_game)
        {
            if (!input_lines_add(&loaded_lines, line))
            {
                success = 0;
                break;
            }
            continue;
        }

        if (strncmp(line, "[pw ", sizeof("[pw ") - 1) == 0)
        {
            if (!parse_player_setting(line, "[pw ", &loaded_params.typepw,
                                      &loaded_params.depthpw))
            {
                success = 0;
                break;
            }
        }
        else if (strncmp(line, "[pb ", sizeof("[pb ") - 1) == 0)
        {
            if (!parse_player_setting(line, "[pb ", &loaded_params.typepb,
                                      &loaded_params.depthpb))
            {
                success = 0;
                break;
            }
        }
        else if (strncmp(line, "[size ", sizeof("[size ") - 1) == 0)
        {
            if (!parse_size_setting(line, &loaded_params.board_size))
            {
                success = 0;
                break;
            }
        }
        else
        {
            success = 0;
            break;
        }
    }

    if (ferror(file))
    {
        success = 0;
    }
    if (fclose(file) != 0)
    {
        success = 0;
    }
    if (!success)
    {
        input_lines_free(&loaded_lines);
        return 0;
    }

    if (!params->is_pw_set)
    {
        params->typepw = loaded_params.typepw;
        params->depthpw = loaded_params.depthpw;
    }
    if (!params->is_pb_set)
    {
        params->typepb = loaded_params.typepb;
        params->depthpb = loaded_params.depthpb;
    }
    if (!params->is_size_set)
    {
        params->board_size = loaded_params.board_size;
    }

    *input_lines = loaded_lines;
    return 1;
}
