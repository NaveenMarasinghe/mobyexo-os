#include <early-vga.h>

#include <string.h>
#include <types.h>

 
uint8_t make_color(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}
 
uint16_t make_vgaentry(char c, uint8_t color) {
    uint16_t c16 = c;
    uint16_t color16 = color;
    return c16 | color16 << 8;
}
 
 
static const size_t VGA_WIDTH = 80;
static const size_t VGA_HEIGHT = 25;
 
size_t console_row;
size_t console_column;
uint8_t console_color;
uint16_t* console_buffer;
 
void console_init() {
    console_row = 0;
    console_column = 0;
    console_color = make_color(COLOR_LIGHT_GREY, COLOR_BLACK);
    console_buffer = (uint16_t*) 0xB8000;
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            console_buffer[index] = make_vgaentry(' ', console_color);
        }
    }
}
 
void console_setcolor(uint8_t color) {
    console_color = color;
}
 
void console_putentryat(char c, uint8_t color, size_t x, size_t y) {
    const size_t index = y * VGA_WIDTH + x;
    console_buffer[index] = make_vgaentry(c, color);
}
 
void console_putchar(char c) {
        switch (c) {
            case LF:
            console_row++;
            console_column = -1;
            if (console_row == VGA_HEIGHT)
                console_row = 0;
            break;
            case CR:
            break;
        default:
            console_putentryat(c, console_color, console_column, console_row);
        }
    if (++console_column == VGA_WIDTH) {
        console_column = 0;
        if (++console_row == VGA_HEIGHT) {
            console_row = 0;
        }
    }
}
 
void console_write(const char* data) {
    size_t datalen = strlen(data);
    for (size_t i = 0; i < datalen; i++)
        console_putchar(data[i]);
}

void cls(){
    console_row = 0;
    console_column = 0;
        console_color = make_color(COLOR_LIGHT_GREY, COLOR_BLACK);

        for (size_t y = 0; y < VGA_HEIGHT; y++) {
                        for (size_t x = 0; x < VGA_WIDTH; x++) {
                                const size_t index = y * VGA_WIDTH + x;
                                console_buffer[index] = make_vgaentry(' ', console_color);
                        }
                }

}

