#include <keyboard.h>
#include <ring_buffer.h>
#include <printk.h>
#include <string.h>
#include <util.h>
#include <interrupts.h>

// Ring buffer for keyboard input
static char kbd_buffer_data[KEYBOARD_BUFFER_SIZE];
static size_t kbd_read_pos = 0;
static size_t kbd_write_pos = 0;
static size_t kbd_count = 0;

// US keyboard scancode to ASCII mapping (Set 2 - QEMU uses this!)
static const char scancode_to_ascii[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '\t', '`', 0,           // 0x00-0x0F
    0, 0, 0, 0, 0, 'q', '1', 0, 0, 0, 'z', 's', 'a', 'w', '2', 0,  // 0x10-0x1F
    0, 'c', 'x', 'd', 'e', '4', '3', 0, 0, ' ', 'v', 'f', 't', 'r', '5', 0, // 0x20-0x2F
    0, 'n', 'b', 'h', 'g', 'y', '6', 0, 0, 0, 'm', 'j', 'u', '7', '8', 0,  // 0x30-0x3F
    0, ',', 'k', 'i', 'o', '0', '9', 0, 0, '.', '/', 'l', ';', 'p', '-', 0, // 0x40-0x4F
    0, 0, '\'', 0, '[', '=', 0, 0, 0, 0, '\n', ']', 0, '\\', 0, 0,  // 0x50-0x5F
    0, 0, 0, 0, 0, 0, '\b', 0, 0, '1', 0, '4', '7', 0, 0, 0,        // 0x60-0x6F
    '0', '.', '2', '5', '6', '8', 0, 0, 0, '+', '3', '-', '*', '9', 0, 0   // 0x70-0x7F
};

static const char scancode_to_ascii_shift[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '\t', '~', 0,           // 0x00-0x0F
    0, 0, 0, 0, 0, 'Q', '!', 0, 0, 0, 'Z', 'S', 'A', 'W', '@', 0,  // 0x10-0x1F
    0, 'C', 'X', 'D', 'E', '$', '#', 0, 0, ' ', 'V', 'F', 'T', 'R', '%', 0, // 0x20-0x2F
    0, 'N', 'B', 'H', 'G', 'Y', '^', 0, 0, 0, 'M', 'J', 'U', '&', '*', 0,  // 0x30-0x3F
    0, '<', 'K', 'I', 'O', ')', '(', 0, 0, '>', '?', 'L', ':', 'P', '_', 0, // 0x40-0x4F
    0, 0, '"', 0, '{', '+', 0, 0, 0, 0, '\n', '}', 0, '|', 0, 0,    // 0x50-0x5F
    0, 0, 0, 0, 0, 0, '\b', 0, 0, '1', 0, '4', '7', 0, 0, 0,        // 0x60-0x6F
    '0', '.', '2', '5', '6', '8', 0, 0, 0, '+', '3', '-', '*', '9', 0, 0   // 0x70-0x7F
};

static int shift_pressed = 0;
static int ctrl_pressed = 0;

void keyboard_init(void) {
    kbd_read_pos = 0;
    kbd_write_pos = 0;
    kbd_count = 0;
    shift_pressed = 0;
    ctrl_pressed = 0;
}

int keyboard_buffer_putchar(char c) {
    if (kbd_count >= KEYBOARD_BUFFER_SIZE) {
        return -1; // Buffer full
    }
    
    kbd_buffer_data[kbd_write_pos] = c;
    kbd_write_pos = (kbd_write_pos + 1) % KEYBOARD_BUFFER_SIZE;
    kbd_count++;
    
    return 0;
}

// Poll for keyboard data directly from port 0x60 (QEMU workaround)
static uint8_t last_scancode = 0;
static int same_count = 0;

static void keyboard_poll(void) {
    uint8_t status = inb(0x64);
    
    // Only read if output buffer is full AND no error flags set
    if ((status & 0x1) && !(status & 0xC0)) {  // Bit 0 = output full, bits 6-7 = error flags
        uint8_t scancode = inb(0x60);
        
        // Filter out repeated garbage scancodes (likely polling artifacts)
        if (scancode == last_scancode) {
            same_count++;
            if (same_count > 2) {
                // Same scancode 3+ times in a row = garbage, ignore it
                return;
            }
        } else {
            same_count = 0;
        }
        last_scancode = scancode;
        
        // Ignore invalid scancodes (0x00, 0xFF are error codes)
        if (scancode == 0x00 || scancode == 0xFF) {
            return;
        }
        
        keyboard_process_scancode(scancode);
        
        // Wait for the buffer to clear
        int timeout = 5000;
        while ((inb(0x64) & 0x1) && timeout-- > 0) {
            for (volatile int i = 0; i < 100; i++);
        }
    }
}

char keyboard_buffer_getchar(void) {
    // Blocking read - wait until data is available
    while (kbd_count == 0) {
        // WORKAROUND: Poll the keyboard port directly since interrupts aren't firing
        keyboard_poll();
        
        // Longer delay between poll attempts to avoid duplicate reads
        for (volatile int i = 0; i < 50000; i++);
    }
    
    char c = kbd_buffer_data[kbd_read_pos];
    kbd_read_pos = (kbd_read_pos + 1) % KEYBOARD_BUFFER_SIZE;
    kbd_count--;
    
    return c;
}

int keyboard_buffer_trygetchar(void) {
    if (kbd_count == 0) {
        return -1; // No data available
    }
    
    char c = kbd_buffer_data[kbd_read_pos];
    kbd_read_pos = (kbd_read_pos + 1) % KEYBOARD_BUFFER_SIZE;
    kbd_count--;
    
    return (int)(unsigned char)c;
}

int keyboard_buffer_available(void) {
    return kbd_count;
}

int keyboard_buffer_read(char *buf, size_t count) {
    size_t i;
    for (i = 0; i < count && kbd_count > 0; i++) {
        buf[i] = kbd_buffer_data[kbd_read_pos];
        kbd_read_pos = (kbd_read_pos + 1) % KEYBOARD_BUFFER_SIZE;
        kbd_count--;
    }
    return i;
}

// Process scancode and convert to ASCII (Scancode Set 2)
static int release_next = 0;
static int extended_next = 0;

void keyboard_process_scancode(uint8_t scancode) {
    // Handle extended scancode prefix (0xE0)
    if (scancode == 0xE0) {
        extended_next = 1;
        return;
    }
    
    // Handle release prefix (0xF0)
    if (scancode == 0xF0) {
        release_next = 1;
        return;
    }
    
    // If this is a key release, ignore it
    if (release_next) {
        release_next = 0;
        extended_next = 0;
        
        // Handle shift release (0x12 = left shift, 0x59 = right shift in Set 2)
        if (scancode == 0x12 || scancode == 0x59) {
            shift_pressed = 0;
        }
        // Handle ctrl release (0x14 = left ctrl in Set 2)
        if (scancode == 0x14) {
            ctrl_pressed = 0;
        }
        
        return;
    }
    
    // Handle special keys (modifier keys)
    if (scancode == 0x12 || scancode == 0x59) {  // Left/Right Shift
        shift_pressed = 1;
        extended_next = 0;
        return;
    }
    
    if (scancode == 0x14) {  // Left Ctrl
        ctrl_pressed = 1;
        extended_next = 0;
        return;
    }
    
    extended_next = 0;
    
    // Convert scancode to ASCII
    char ascii = 0;
    if (scancode < sizeof(scancode_to_ascii)) {
        if (shift_pressed) {
            ascii = scancode_to_ascii_shift[scancode];
        } else {
            ascii = scancode_to_ascii[scancode];
        }
    }
    
    if (ascii) {
        // Handle Ctrl combinations
        if (ctrl_pressed && ascii >= 'a' && ascii <= 'z') {
            ascii = ascii - 'a' + 1; // Ctrl+A = 1, Ctrl+B = 2, etc.
        } else if (ctrl_pressed && ascii >= 'A' && ascii <= 'Z') {
            ascii = ascii - 'A' + 1;
        }
        
        keyboard_buffer_putchar(ascii);
        
        // Echo character to console for debugging
        // printk("%c", ascii);
    }
}

// Keyboard interrupt handler
int keyboard_interrupt_handler(void *dev, uint32_t err, void *regs) {
    (void)dev;
    (void)err;
    (void)regs;
    
    // Read scancode from keyboard port (MUST read to clear interrupt)
    uint8_t scancode = inb(0x60);
    
    // Process the scancode
    keyboard_process_scancode(scancode);
    
    return 0;
}

// Initialize keyboard interrupt (register IRQ 1)
void keyboard_interrupt_init(void) {
    // IRQ 1 = keyboard, mapped to interrupt 0x21 (33)
    register_interrupt_handler(0x21, keyboard_interrupt_handler, 1, NULL);
    enable_irq(1);
}
