#ifndef __EARLY_VGA_H__ //__EARL_VGA_H__
#define __EARLY_VGA_H__

#include <types.h>

#define CONSOLE_WIDTH 80
#define CONSOLE_HEIGHT 25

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

struct __console_line__;
typedef struct __console_line__ console_line_t;

struct __console_line__ {
    char line[CONSOLE_WIDTH];
};

void console_init();

inline uint8_t __make_color__(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}

inline uint16_t __make_vgaentry__(char c, uint8_t color) {
    uint16_t c16 = c;
    uint16_t color16 = color;
    return c16 | color16 << 8;
}

void __console_putentryat2__(char c, uint8_t color, size_t x);

uint8_t __console_putchar2__(char c);

void console_write2(const char* data);

void console_init2(int serdev_addr);

void __ring_buffer2vga_cp__(console_line_t *arg);

void __sync__();

void __console_memcpy__(char c, uint8_t color, size_t pos);

uint8_t __console_add_line__();

#endif //__EARLY_VGA_H__

