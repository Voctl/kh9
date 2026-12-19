/*
 * vfs.c - fd table on top of fat16 + console, nothing fancier.
 *
 * files are read-only for now (fat16 has no write path yet)
 * and only live in the root dir, so a "path" here is really
 * just an 8.3 name like "HELLO.TXT".
 */

#include "vfs.h"
#include "keyboard.h"
#include "vga.h"
#include "fat16/fat16.h"

#define VFS_MAX_FD   8
#define VFS_NAME_LEN 13 /* "HELLO.TXT" + nul */

typedef struct {
    U8 used;
    char name[VFS_NAME_LEN];
    U32 offset;
} vfs_file_t;

/* 0/1/2 are always taken (stdin/stdout/stderr), files start at 3 */
static vfs_file_t files[VFS_MAX_FD] = {
    { 1, "", 0 },
    { 1, "", 0 },
    { 1, "", 0 },
};

static I64 bad_fd(I64 fd)
{
    return fd < 0 || fd >= VFS_MAX_FD || !files[fd].used;
}

I64 vfs_open(const char *path)
{
    U8 probe;
    I64 fd;
    U32 i;

    if (!path || !*path) return -1;

    /* a 1-byte read tells us the file exists; an empty file reads 0 */
    if (fat16_read_at(path, &probe, 1, 0) < 0) return -1;

    for (fd = 3; fd < VFS_MAX_FD; fd++) {
        if (!files[fd].used) break;
    }
    if (fd >= VFS_MAX_FD) return -1;

    for (i = 0; i < VFS_NAME_LEN - 1 && path[i]; i++) {
        files[fd].name[i] = path[i];
    }
    files[fd].name[i] = '\0';
    files[fd].offset = 0;
    files[fd].used = 1;
    return fd;
}

I64 vfs_read(I64 fd, U8 *buffer, U32 count)
{
    I64 n;
    U32 i;

    if (bad_fd(fd) || !buffer) return -1;
    if (count == 0) return 0;

    if (fd == 0) { /* keyboard: block until we get a line or fill up */
        for (i = 0; i < count; i++) {
            char c;
            while (!keyboard_poll_char(&c)) { }
            buffer[i] = (U8)c;
            if (c == '\n') return (I64)(i + 1);
        }
        return (I64)i;
    }
    if (fd == 1 || fd == 2) return -1; /* stdout/stderr are write-only */

    n = fat16_read_at(files[fd].name, buffer, count, files[fd].offset);
    if (n > 0) files[fd].offset += (U32)n;
    return n;
}

I64 vfs_write(I64 fd, const U8 *buffer, U32 count)
{
    U32 i;

    if (bad_fd(fd) || !buffer) return -1;

    if (fd == 1 || fd == 2) {
        for (i = 0; i < count; i++) {
            U8 ch[2];
            ch[0] = buffer[i];
            ch[1] = 0;
            if (fd == 2) putstr_color((STR8_C)ch, COLOR_RED);
            else         putstr((STR8_C)ch);
        }
        return (I64)count;
    }
    return -1; /* stdin and files are not writable (yet) */
}

I64 vfs_close(I64 fd)
{
    if (bad_fd(fd)) return -1;
    if (fd < 3) return -1; /* keep stdio open for now */

    files[fd].used = 0;
    files[fd].name[0] = '\0';
    files[fd].offset = 0;
    return 0;
}
