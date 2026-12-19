/*
 * vfs.h - smallest fd layer that makes sense for now.
 *
 * fd 0 reads the keyboard, 1 and 2 write to the screen,
 * anything above that is a read-only fat16 file. there is
 * no real path handling yet: names are fat16 8.3 names in
 * the root directory, same as fat16_read() always did.
 *
 * when ring3 lands these just become the read/write/open
 * syscall bodies, the fd numbers stay the same.
 */

#ifndef VFS_H
#define VFS_H

#include "types.h"

I64 vfs_open(const char *path);
I64 vfs_read(I64 fd, U8 *buffer, U32 count);
I64 vfs_write(I64 fd, const U8 *buffer, U32 count);
I64 vfs_close(I64 fd);

#endif
