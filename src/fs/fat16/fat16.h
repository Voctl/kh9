#ifndef FAT16_H
#define FAT16_H

#include "types.h"

I64 fat16_init(U0);
U0 fat16_list(U0);
I64 fat16_read(const char *name, U8 *buffer, U32 buffer_size);
/* like fat16_read but starts at offset; short read at EOF, 0 when past it */
I64 fat16_read_at(const char *name, U8 *buffer, U32 buffer_size, U32 offset);

#endif /* FAT16_H */
