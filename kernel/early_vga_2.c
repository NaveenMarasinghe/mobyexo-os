#include <early_vga_2.h>
#include <early_uart.h>
#include <string.h>
#include <ring_buffer.h>

DEFINE_RING_BUFFER(console_line_t)

console_line_t buffer[CONSOLE_HEIGHT];
ring_buffer(console_line_t) buffer_rb;
ring_buffer(console_line_t) *rb_ptr;

size_t console_row;
size_t console_column;
uint8_t console_color;
uint16_t* console_buffer;
int serdev_addr;
size_t copy_offset;
console_line_t cl;
uint8_t serio_lf_flag;

void console_init2(int serdev_id) {
    //Initialize the row console buffer
    rb_ptr = new_ring_buffer(console_line_t, &buffer_rb, buffer, CONSOLE_HEIGHT);
    console_row = 0;
    console_column = 0;
    copy_offset = 0;
    console_color = __make_color__(COLOR_LIGHT_GREY, COLOR_BLACK);
    console_buffer = (uint16_t*) 0xB8000;
    serio_lf_flag = 0;
    if (serdev_id != -1)
	serdev_addr = early_uart_allocate_port_by_id(serdev_id, 9600);
    else 
	serdev_addr = -1;
    for (size_t x = 0; x < CONSOLE_WIDTH; x++) {
	cl.line[x] = __make_vgaentry__('\0', console_color);
    }
    for (size_t y = 0; y < CONSOLE_HEIGHT; y++) {
	for (size_t x = 0; x < CONSOLE_WIDTH; x++) {
	    const size_t index = y * CONSOLE_WIDTH + x;
	    __console_memcpy__('\0', console_color, index);
	}
    }
}

void __console_putentryat2__(char c, uint8_t color, size_t x) {
    console_line_t *last_cl = peek_tail(rb_ptr);
    if (last_cl) {
	last_cl->line[x] = __make_vgaentry__(c, color);
    }
}

uint8_t __console_add_line__() {
    uint8_t sync_flag = 0;
    if (item_count(rb_ptr) == CONSOLE_HEIGHT) {
	pop(rb_ptr);
	console_row = CONSOLE_HEIGHT - 1;
	sync_flag = 1;
    }
    push(rb_ptr, &cl);
    return sync_flag;
}

uint8_t __console_putchar2__(char c) {
    uint8_t write_flag = 0;
    uint8_t sync_flag = 0;
    switch (c) {
	case LF:
	    console_row++;
	    console_column = 0;
            //Add line to ring buffer...
	    sync_flag = __console_add_line__();
	    serio_lf_flag = 1;
	    break;
	case CR:
	    break;
	case '\b':  // Backspace
	    if (console_column > 0) {
		console_column--;
		// Overwrite the character with a space
		__console_putentryat2__(' ', console_color, console_column);
		// Update VGA memory directly
		size_t pos = (console_row * CONSOLE_WIDTH) + console_column;
		__console_memcpy__(' ', console_color, pos);
	    }
	    break;
	default:
	    write_flag = 1;
	    if (console_column == CONSOLE_WIDTH) {
                console_column = 0;
                console_row++;
		//Add line to ring buffer...
	        sync_flag = __console_add_line__();
		serio_lf_flag = 1;
	    }
	    if (item_count(rb_ptr) == 0) {
		push(rb_ptr, &cl);
	    }
    }
    if (write_flag) {
        __console_putentryat2__(c, console_color, console_column);
	if (!sync_flag) {
	    //Write byte directly to the console memory, no line was added so no need for a
	    //full sync.
	    size_t pos = (console_row * CONSOLE_WIDTH) + console_column;
	    __console_memcpy__(c, console_color, pos);
	}
	console_column++;
    }
    if (serdev_addr != -1) {
	if (serio_lf_flag) {
	    early_uart_write(serdev_addr, (uint8_t)'\n'); 
	    serio_lf_flag = 0;
	}
	if (c != '\n')
	    early_uart_write(serdev_addr, (uint8_t)c); 
    }
    return sync_flag;
}

void console_write2(const char* data) {
    size_t datalen = strlen(data);
    uint8_t sync_flag = 0;
    for (size_t i = 0; i < datalen; i++)
	sync_flag = __console_putchar2__(data[i]);
    if (sync_flag)
        __sync__();
}

void __ring_buffer2vga_cp__(console_line_t *arg) {
    for (size_t i = 0; i<CONSOLE_WIDTH; i++) {
	__console_memcpy__(arg->line[i], console_color, copy_offset);
	copy_offset++;
    }
}


void __sync__() {
    copy_offset = 0;
    iterate(rb_ptr, __ring_buffer2vga_cp__);
}

void __console_memcpy__(char c, uint8_t color, size_t pos) {
    console_buffer[pos] = __make_vgaentry__(c, color);
}

