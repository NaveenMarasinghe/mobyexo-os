#include <syscall_io.h>
#include <keyboard.h>
#include <printk.h>
#include <string.h>

// File descriptor constants
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

int syscall_read(int fd, void *buf, size_t count) {
    if (!buf || count == 0) {
        return -1;
    }
    
    // Only support stdin for now
    if (fd != STDIN_FILENO) {
        return -1;
    }
    
    // Read from keyboard buffer
    char *cbuf = (char *)buf;
    size_t bytes_read = 0;
    
    // Read up to count bytes or until newline
    for (bytes_read = 0; bytes_read < count - 1; bytes_read++) {
        char c = keyboard_buffer_getchar();
        
        if (c == '\n') {
            cbuf[bytes_read] = '\n';
            bytes_read++;
            break;
        } else if (c >= 32 && c < 127) {
            // Printable character
            cbuf[bytes_read] = c;
        } else if (c == '\b' || c == 127) {
            // Pass backspace/delete to user space for handling
            cbuf[bytes_read] = c;
        } else {
            // Skip other non-printable characters
            bytes_read--;
        }
    }
    
    cbuf[bytes_read] = '\0';
    return bytes_read;
}

int syscall_write(int fd, const void *buf, size_t count) {
    if (!buf || count == 0) {
        return 0;
    }
    
    // Only support stdout and stderr for now
    if (fd != STDOUT_FILENO && fd != STDERR_FILENO) {
        return -1;
    }
    
    const char *cbuf = (const char *)buf;
    for (size_t i = 0; i < count; i++) {
        printk("%c", cbuf[i]);
    }
    
    return count;
}

int syscall_getchar(void) {
    char c = keyboard_buffer_getchar();
    
    // No echo in kernel space - let user space handle echoing
    
    return (int)(unsigned char)c;
}
