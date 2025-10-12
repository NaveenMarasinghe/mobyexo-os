#ifndef VGA_TXT_DRIVER_H
#define VGA_TXT_DRIVER_H

#include <types.h>

#define	LF	'\n'
#define CR	'\r'

/* Hardware text mode color constants. */
enum vga_color {
	COLOR_BLACK = 0,
	COLOR_BLUE = 1,
	COLOR_GREEN = 2,
	COLOR_CYAN = 3,
	COLOR_RED = 4,
	COLOR_MAGENTA = 5,
	COLOR_BROWN = 6,
	COLOR_LIGHT_GREY = 7,
	COLOR_DARK_GREY = 8,
	COLOR_LIGHT_BLUE = 9,
	COLOR_LIGHT_GREEN = 10,
	COLOR_LIGHT_CYAN = 11,
	COLOR_LIGHT_RED = 12,
	COLOR_LIGHT_MAGENTA = 13,
	COLOR_LIGHT_BROWN = 14,
	COLOR_WHITE = 15,
};

void console_init();

void console_setcolor(uint8_t color);

void console_putchar(char c);

void console_write(const char* data);

uint16_t make_vgaentry(char c, uint8_t color);

uint8_t make_color(enum vga_color fg, enum vga_color bg);

#endif //VGA_TXT_DRIVER_H
