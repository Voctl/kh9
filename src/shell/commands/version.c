#include "vga.h"
#include "types.h"
#include "commands.h"

static U0 kh9(U0){
    putstr_color((STR8_C)"kh9", COLOR_GREEN);
}

U0 cmd_version(char *args){
    (U0)args;
    kh9();
    putstr((STR8_C)" - kh9 v1.1.0\n");
}
