#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board.h"
#include "load.h"

#define HEADER_LINE_SIZE 256

static int parse_player_setting(char *line, const char *prefix,
                                enum PlayerType *type, int *depth)
{
    size_t line_length;
    size_t prefix_length;
    int parsed_type;

    line_length = strlen(line);
    prefix_length = strlen(prefix);
    if (line_length <= prefix_length + 1 ||
        line[line_length - 1] != ']') {
        return 0;
    }

    line[line_length - 1] = '\0';
    parsed_type = get_player_type(line + prefix_length, depth);
    if (parsed_type < 0) {
        return 0;
    }

    *type = (enum PlayerType)parsed_type;
    return 1;
}

static int parse_size_setting(char *line, int *board_size)
{
    char *end;
    long parsed_size;
    const char *value;
    size_t line_length;

    line_length = strlen(line);
    if (line_length <= sizeof("[size ") - 1 + 1 ||
        line[line_length - 1] != ']') {
        return 0;
    }

    line[line_length - 1] = '\0';
    value = line + sizeof("[size ") - 1;
    errno = 0;
    parsed_size = strtol(value, &end, 10);
    if (value[0] == '\0' || errno == ERANGE || *end != '\0' ||
        parsed_size < 4 || parsed_size > MAX_BOARD_SIZE ||
        parsed_size % 2 != 0) {
        return 0;
    }

    *board_size = (int)parsed_size;
    return 1;
}

int load_game_params(const char *filename, GameParams *params)
{
    FILE *file;
    GameParams loaded_params;
    char line[HEADER_LINE_SIZE];
    int success;
    int character;

    if (filename == NULL || params == NULL) {
        return 0;
    }

    file = fopen(filename, "r");
    if (file == NULL) {
        return 0;
    }

    loaded_params = *params;
    success = 1;
    while (fgets(line, sizeof(line), file) != NULL) {
        if (strchr(line, '\n') == NULL) {
            character = fgetc(file);
            if (character != EOF) {
                success = 0;
                break;
            }
        }

        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        if (strcmp(line, "[game]") == 0) {
            break;
        }

        if (strncmp(line, "[pw ", sizeof("[pw ") - 1) == 0) {
            if (!parse_player_setting(line, "[pw ", &loaded_params.typepw,
                                      &loaded_params.depthpw)) {
                success = 0;
                break;
            }
        } else if (strncmp(line, "[pb ", sizeof("[pb ") - 1) == 0) {
            if (!parse_player_setting(line, "[pb ", &loaded_params.typepb,
                                      &loaded_params.depthpb)) {
                success = 0;
                break;
            }
        } else if (strncmp(line, "[size ", sizeof("[size ") - 1) == 0) {
            if (!parse_size_setting(line, &loaded_params.board_size)) {
                success = 0;
                break;
            }
        } else {
            success = 0;
            break;
        }
    }

    if (ferror(file)) {
        success = 0;
    }
    if (fclose(file) != 0) {
        success = 0;
    }
    if (!success) {
        return 0;
    }

    if (!params->is_pw_set) {
        params->typepw = loaded_params.typepw;
        params->depthpw = loaded_params.depthpw;
    }
    if (!params->is_pb_set) {
        params->typepb = loaded_params.typepb;
        params->depthpb = loaded_params.depthpb;
    }
    if (!params->is_size_set) {
        params->board_size = loaded_params.board_size;
    }

    return 1;
}
