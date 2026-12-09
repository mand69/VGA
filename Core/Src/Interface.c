#include <stdlib.h>
#include <string.h>
#include "Interface.h"

//struct naar logic layer:
struct logic_layer {
    const char *arg0; int arg1; int arg2; int arg3; int arg4; int arg5; int arg6; int arg7; int arg8; int arg9; int arg10; int arg11; int arg12;
} vars;

int fill_struct_logic_layer(const char *arg0, int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10, int arg11, int arg12)
{
    vars.arg0 = "line";
    vars.arg1 = 100;

}