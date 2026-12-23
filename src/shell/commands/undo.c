#include "commands.h"
#include "types.h"
#include "vga.h"

U0 cmd_undo(char *args) {
  (U0) args;
  putstr_color((STR8_C) "Lmao yeah, fair enough I completely misunderstood what the question meant. I was thinking about basic OS internals, not actual unique features. One idea could be an undoable filesystem in the shell. Commands like rm, mv and cp could be reversible with a simple undo command. Could be pretty cool to have something like that built directly into kh9.\n", COLOR_RED);

}
