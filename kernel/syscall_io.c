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
        
        // Echo the character
        if (c == '\b') {
            // Handle backspace
            if (bytes_read > 0) {
                bytes_read--;
                printk("\b \b"); // Erase character on screen
                bytes_read--; // Compensate for loop increment
            }
            continue;
        } else if (c == '\n') {
            printk("\n");
            cbuf[bytes_read] = '\n';
            bytes_read++;
            break;
        } else if (c >= 32 && c < 127) {
            // Printable character
            printk("%c", c);
            cbuf[bytes_read] = c;
        } else {
            // Skip non-printable characters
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
    
    // Echo the character
    if (c == '\n') {
        printk("\n");
    } else if (c >= 32 && c < 127) {
        printk("%c", c);
    }
    
    return (int)(unsigned char)c;
}
