#include <string.h>
#include "Interface.h"
#include "Logic.h"

int fill_struct_logic_layer(char *input)
{
    struct logic_layer vars = {0};
    char *part;

    if (input == NULL)
        return -1;

    part = strtok(input, ",");
    while (part != NULL)
    {
        if (vars.count >= LOGIC_MAX_PARTS)
            return -1;

        vars.parts[vars.count++] = part;
        part = strtok(NULL, ",");
    }

    return Logic_case(&vars);
}