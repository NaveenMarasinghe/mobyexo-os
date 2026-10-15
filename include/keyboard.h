#ifndef __KEYBOARD_H__
#define __KEYBOARD_H__

#include <types.h>

#define KEYBOARD_BUFFER_SIZE 256

// Initialize keyboard buffer system
void keyboard_init(void);

// Add character to keyboard buffer (called from interrupt handler)
int keyboard_buffer_putchar(char c);

// Get character from keyboard buffer (blocking)
char keyboard_buffer_getchar(void);

// Get character from keyboard buffer (non-blocking, returns -1 if empty)
int keyboard_buffer_trygetchar(void);

// Check if keyboard buffer has data
int keyboard_buffer_available(void);

// Read multiple characters from keyboard buffer
int keyboard_buffer_read(char *buf, size_t count);

#endif //__KEYBOARD_H__
