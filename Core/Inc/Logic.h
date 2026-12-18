#ifndef LOGIC_H
#define LOGIC_H

#define LOGIC_MAX_PARTS 13

struct logic_layer
{
    const char *parts[LOGIC_MAX_PARTS];
    int count;
};

int Logic_case(const struct logic_layer *command);

#endif
