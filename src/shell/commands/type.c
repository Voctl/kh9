#include "commands.h"
#include "types.h"
#include "vga.h"
#include "../../fs/vfs.h"

/* static, not a stack local: the kernel stack is only 4096 bytes total */
static U8 buf[512];

U0 cmd_type(char *args)
{
    I64 fd, n;

    if (!args || !*args) {
        putstr_color((STR8_C) " [ ERROR ] ", COLOR_RED);
        putstr((STR8_C) "usage: cat <filename>\n");
        return;
    }

    fd = vfs_open(args);
    if (fd < 0) {
        putstr_color((STR8_C) " [ ERROR ] ", COLOR_RED);
        putstr((STR8_C) "file not found: ");
        putstr((STR8_C)args);
        return;
    }

    while ((n = vfs_read(fd, buf, sizeof(buf))) > 0) {
        vfs_write(1, buf, (U32)n); /* 1 = stdout */
    }
    vfs_close(fd);

    if (n < 0) {
        putstr_color((STR8_C) " [ ERROR ] ", COLOR_RED);
        putstr((STR8_C) "read failed\n");
    }
}
