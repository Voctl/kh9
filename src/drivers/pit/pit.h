#ifndef PIT_H
#define PIT_H

#include "types.h"

void init_timer(U32 frequency);
void sleep(U32 ms);

extern U32 volatile tick;
extern U32 timer_frequency;

#endif
