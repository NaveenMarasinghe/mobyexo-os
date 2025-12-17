#ifndef __SYSCALL_IO_H__
#define __SYSCALL_IO_H__

#include <types.h>

/*
 * name: read
 * description: Read data from a file descriptor
 * args:
 *      - fd: File descriptor (0 for stdin)
 *      - buf: Buffer to read into
 *      - count: Number of bytes to read
 * returns: Number of bytes read, or -1 on error
 */
int syscall_read(int fd, void *buf, size_t count);

/*
 * name: write
 * description: Write data to a file descriptor
 * args:
 *      - fd: File descriptor (1 for stdout, 2 for stderr)
 *      - buf: Buffer to write from
 *      - count: Number of bytes to write
 * returns: Number of bytes written, or -1 on error
 */
int syscall_write(int fd, const void *buf, size_t count);

/*
 * name: getchar
 * description: Get a single character from stdin (blocking)
 * returns: Character read, or -1 on error
 */
int syscall_getchar(void);

#endif //__SYSCALL_IO_H__
