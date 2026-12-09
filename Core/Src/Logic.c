#include "Logic.h"
#include <string.h>

enum logic_command
{
    COMMAND_UNKNOWN,
    LINE,
    TEXT,
    CLEAR_SCREEN,
    BITMAP,
    RECHTHOEK,
    WAIT
};

static enum logic_command get_command(const char *name)
{
    if (strcmp(name, "lijn") == 0 || strcmp(name, "line") == 0)
        return LINE;
    if (strcmp(name, "text") == 0)
        return TEXT;
    if (strcmp(name, "clearscreen") == 0)
        return CLEAR_SCREEN;
    if (strcmp(name, "wait") == 0)
        return WAIT;
    if (strcmp(name, "bitmap") == 0)
        return BITMAP;
    if (strcmp(name, "rechthoek") == 0 || strcmp(name, "rectangle") == 0)
        return RECHTHOEK;

    return COMMAND_UNKNOWN;
}

int Logic_case(const struct logic_layer *command)
{
    if (command == NULL || command->count == 0 || command->parts[0] == NULL)
        return -1;

    switch (get_command(command->parts[0]))
    {
        case LINE:
            return 0;
        case TEXT:
            return 0;
        case CLEAR_SCREEN:
            return 0;
        case BITMAP:
            return 0;
        case RECHTHOEK:
            return 0;
        case WAIT:
            return 0;
        default:
            return -1;
    }
}