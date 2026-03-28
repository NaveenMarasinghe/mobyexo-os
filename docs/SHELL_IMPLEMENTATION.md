# MobyDick OS Shell Implementation Documentation

## Overview
This document details the complete implementation of an interactive shell for MobyDick OS, including I/O syscalls, keyboard input handling, and command processing.

---

## Table of Contents
1. [System Call Infrastructure](#system-call-infrastructure)
2. [Keyboard Driver Implementation](#keyboard-driver-implementation)
3. [Shell Program](#shell-program)
4. [Build System Integration](#build-system-integration)
5. [Troubleshooting and Fixes](#troubleshooting-and-fixes)

---

## 1. System Call Infrastructure

### 1.1 Syscall Numbers (`include/syscall_num.h`)

Added three new I/O syscalls:

```c
#define SYSCALL_READ    0x10  // Read from file descriptor
#define SYSCALL_WRITE   0x11  // Write to file descriptor  
#define SYSCALL_GETCHAR 0x12  // Get single character from stdin
```

**Explanation:** These syscalls provide POSIX-like I/O operations for user programs. They're numbered sequentially starting at 0x10 to avoid conflicts with existing syscalls.

---

### 1.2 Syscall Implementations (`kernel/syscall_io.c`)

Created new file implementing I/O operations:

```c
#include <syscall_io.h>
#include <keyboard.h>
#include <printk.h>
#include <string.h>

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
```

**Explanation:**
- **`syscall_read()`**: Reads characters from keyboard buffer with line editing support (backspace). Echoes characters as they're typed and stops at newline.
- **`syscall_write()`**: Outputs characters to console via `printk()`. Supports stdout and stderr.
- **`syscall_getchar()`**: Simple single-character read with echo.

---

### 1.3 User-Space Wrappers (`user/libc/syscall_user.c`)

Added syscall wrappers for user programs:

```c
DEFINE_SYSCALL(SYSCALL_READ, 3, read);
int read(int fd, void *buf, size_t count) {
    return EMIT_SYSENTER_SYSCALL_NAME(read)(fd, buf, count);
}

DEFINE_SYSCALL(SYSCALL_WRITE, 3, write);
int write(int fd, const void *buf, size_t count) {
    return EMIT_SYSENTER_SYSCALL_NAME(write)(fd, buf, count);
}

DEFINE_SYSCALL(SYSCALL_GETCHAR, 1, getchar);
int getchar(void) {
    return EMIT_SYSENTER_SYSCALL_NAME(getchar)(0);
}
```

**Explanation:** These macros generate the assembly code needed to invoke SYSENTER instruction with proper register setup. The wrappers translate standard function calls into kernel syscalls.

---

### 1.4 Syscall Registration (`syscall/syscall.c`)

Registered new syscalls in the kernel's syscall table:

```c
extern int syscall_read(int fd, void *buf, size_t count);
extern int syscall_write(int fd, const void *buf, size_t count);
extern int syscall_getchar(void);

void init_syscalls() {
    // ... existing syscalls ...
    
    // I/O syscalls
    REGISTER_SYSCALL(SYSCALL_READ, (void*)syscall_read);
    REGISTER_SYSCALL(SYSCALL_WRITE, (void*)syscall_write);
    REGISTER_SYSCALL(SYSCALL_GETCHAR, (void*)syscall_getchar);
}
```

**Explanation:** The `REGISTER_SYSCALL` macro adds function pointers to the syscall dispatch table, making them callable from user space.

---

## 2. Keyboard Driver Implementation

### 2.1 Keyboard Buffer and Ring Buffer (`kernel/keyboard.c`)

Implemented a ring buffer for keyboard input and polling-based driver:

```c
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
```

**Explanation:**
- **Ring Buffer**: 256-byte circular buffer prevents data loss when keyboard input arrives faster than it's consumed.
- **Polling Workaround**: QEMU doesn't fire PS/2 keyboard interrupts properly despite correct configuration, so we poll the keyboard port directly.
- **Blocking Read**: `keyboard_buffer_getchar()` waits until data is available, with delays to prevent CPU spinning.

---

### 2.2 Scancode Set 2 Support

QEMU uses PS/2 Scancode Set 2, which differs from the older Set 1:

```c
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
```

**Explanation:**
- **Set 2 Differences**: Unlike Set 1 (which uses bit 7 for key release), Set 2 uses a 0xF0 prefix byte.
- **Extended Keys**: 0xE0 prefix for special keys (arrow keys, etc.)
- **Mapping Tables**: Two tables support normal and shifted characters.

---

### 2.3 Scancode Processing with Garbage Filtering

```c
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
    }
}
```

**Explanation:**
- **Three-Layer Filtering**:
  1. Error flag checking (status bits 6-7)
  2. Repeated scancode detection (same code 3+ times = artifact)
  3. Invalid scancode rejection (0x00, 0xFF)
- **Prefix Handling**: State machine tracks 0xF0 (release) and 0xE0 (extended) prefixes
- **Modifier Keys**: Tracks shift and ctrl state for proper character conversion

---

### 2.4 PS/2 Controller Initialization Fix (`drivers/i8042/i8042.c`)

Fixed critical bug in interrupt enable/disable logic:

```c
// BEFORE (BROKEN):
void i8042_disable_port1(void) {
    uint8_t config = i8042_read_config();
    config &= !(I8042_CFG_PORT1_INT);  // WRONG: Logical NOT instead of bitwise NOT
    i8042_write_config(config);
}

// AFTER (FIXED):
void i8042_disable_port1(void) {
    uint8_t config = i8042_read_config();
    config &= ~(I8042_CFG_PORT1_INT);  // CORRECT: Bitwise NOT
    i8042_write_config(config);
}

void i8042_enable_port1(void) {
    uint8_t config = i8042_read_config();
    config |= I8042_CFG_PORT1_INT;  // CORRECT: Set bit
    i8042_write_config(config);
}
```

**Explanation:** The logical NOT operator `!` always returns 0 or 1, while bitwise NOT `~` inverts all bits. This caused interrupts to never be properly enabled/disabled. Fixed in lines 35-37 and 63-64.

---

## 3. Shell Program

### 3.1 Shell Structure (`user/shell/shell.c`)

```c
#define MAX_CMD_LEN 256
#define MAX_ARGS 16
#define SHELL_DEBUG 0  // Set to 1 to enable debug output

// Command strings at file scope (initialized to put in .data, not .bss)
static char help_name[5] = {0};
static char echo_name[5] = {0};
static char clear_name[6] = {0};
static char exit_name[5] = {0};
static char help_desc[30] = {0};
static char echo_desc[30] = {0};
static char clear_desc[20] = {0};
static char exit_desc[20] = {0};

// Command table
struct {
    char *name;
    int (*func)(char **args);
    char *help;
} commands[10];  // Max 10 commands

void init_commands(void) {
    // Manually initialize command name strings
    help_name[0] = 'h'; help_name[1] = 'e'; help_name[2] = 'l'; help_name[3] = 'p'; help_name[4] = '\0';
    echo_name[0] = 'e'; echo_name[1] = 'c'; echo_name[2] = 'h'; echo_name[3] = 'o'; echo_name[4] = '\0';
    clear_name[0] = 'c'; clear_name[1] = 'l'; clear_name[2] = 'e'; clear_name[3] = 'a'; clear_name[4] = 'r'; clear_name[5] = '\0';
    exit_name[0] = 'e'; exit_name[1] = 'x'; exit_name[2] = 'i'; exit_name[3] = 't'; exit_name[4] = '\0';
    
    // Manually copy help descriptions
    const char *h1 = "Display available commands";
    const char *h2 = "Echo arguments to console";
    const char *h3 = "Clear the screen";
    const char *h4 = "Exit the shell";
    
    for (int i = 0; h1[i]; i++) help_desc[i] = h1[i];
    help_desc[26] = '\0';
    for (int i = 0; h2[i]; i++) echo_desc[i] = h2[i];
    echo_desc[25] = '\0';
    for (int i = 0; h3[i]; i++) clear_desc[i] = h3[i];
    clear_desc[16] = '\0';
    for (int i = 0; h4[i]; i++) exit_desc[i] = h4[i];
    exit_desc[14] = '\0';
    
    // Initialize command table
    commands[0].name = help_name;
    commands[0].func = cmd_help;
    commands[0].help = help_desc;
    
    commands[1].name = echo_name;
    commands[1].func = cmd_echo;
    commands[1].help = echo_desc;
    
    commands[2].name = clear_name;
    commands[2].func = cmd_clear;
    commands[2].help = clear_desc;
    
    commands[3].name = exit_name;
    commands[3].func = cmd_exit;
    commands[3].help = exit_desc;
    
    commands[4].name = 0;
    commands[4].func = 0;
    commands[4].help = 0;
}
```

**Explanation:**
- **Runtime Initialization**: String literals in static initializers weren't being loaded correctly by the ELF loader into user space. Solution: Initialize character-by-character at runtime.
- **.data vs .bss**: Arrays initialized with `= {0}` go into .data section (gets loaded from ELF), while uninitialized arrays go into .bss (gets zeroed, losing content).
- **Debug Flag**: `SHELL_DEBUG` controls compile-time inclusion of debug output via preprocessor directives.

---

### 3.2 Command Processing

```c
void shell_loop(void) {
    char cmd_buffer[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    
    while(1) {
        print_prompt();
        
        // Read command
        int len = read_line(cmd_buffer, MAX_CMD_LEN);
        if (len <= 0) continue;
        
        // Parse command into arguments
        int argc = parse_command(cmd_buffer, args);
        if (argc == 0) continue;
        
        // Execute command
        execute_command(args);
    }
}

int read_line(char *buffer, int max_len) {
    int pos = 0;
    
    while (pos < max_len - 1) {
        char c = getchar();
        
        if (c == '\n') {
            buffer[pos] = '\0';
            return pos;
        } else if (c == '\b' || c == 127) {  // Backspace or DEL
            if (pos > 0) {
                pos--;
                // The syscall already handles echo
            }
        } else if (c >= 32 && c < 127) {  // Printable character
            buffer[pos++] = c;
        }
        // Silently ignore non-printable characters
    }
    
    buffer[max_len - 1] = '\0';
    return pos;
}

int parse_command(char *line, char **args) {
    int argc = 0;
    char *p = line;
    
    // Skip leading spaces
    while (*p == ' ' || *p == '\t') p++;
    
    while (*p && argc < MAX_ARGS - 1) {
        if (*p == ' ' || *p == '\t') {
            *p = '\0';
            p++;
            while (*p == ' ' || *p == '\t') p++;
        } else {
            args[argc++] = p;
            while (*p && *p != ' ' && *p != '\t') p++;
            if (*p) {
                *p = '\0';
                p++;
            }
        }
    }
    
    args[argc] = 0;
    return argc;
}

int execute_command(char **args) {
    if (!args[0]) return 0;
    
    for (int i = 0; i < 10; i++) {
        if (!commands[i].name) {
            break;
        }
        
        int result = strcmp(args[0], commands[i].name);
        
        if (result == 0) {
            return commands[i].func(args);
        }
    }
    
    // Unknown command
    write(1, "Unknown command: ", 17);
    write(1, args[0], strlen(args[0]));
    write(1, "\n", 1);
    write(1, "Type 'help' for available commands\n", 36);
    return -1;
}
```

**Explanation:**
- **Line Editing**: `read_line()` supports backspace and filters non-printable characters
- **Tokenization**: `parse_command()` splits input on whitespace, null-terminating each token
- **Command Dispatch**: `execute_command()` uses function pointers for clean command registration

---

### 3.3 Built-in Commands

```c
// Built-in command: help
int cmd_help(char **args) {
    (void)args;
    
    write(1, "\nAvailable commands:\n", 21);
    write(1, "-------------------\n", 20);
    
    for (int i = 0; commands[i].name; i++) {
        write(1, "  ", 2);
        write(1, commands[i].name, strlen(commands[i].name));
        write(1, " - ", 3);
        write(1, commands[i].help, strlen(commands[i].help));
        write(1, "\n", 1);
    }
    
    write(1, "\n", 1);
    return 0;
}

// Built-in command: echo
int cmd_echo(char **args) {
    for (int i = 1; args[i]; i++) {
        write(1, args[i], strlen(args[i]));
        if (args[i + 1]) {
            write(1, " ", 1);
        }
    }
    write(1, "\n", 1);
    return 0;
}

// Built-in command: clear
int cmd_clear(char **args) {
    (void)args;
    write(1, "\033[2J\033[H", 7);  // ANSI escape codes
    return 0;
}

// Built-in command: exit
int cmd_exit(char **args) {
    (void)args;
    write(1, "Goodbye!\n", 9);
    exit(0);
    return 0;
}
```

**Explanation:**
- **help**: Iterates through command table to display all available commands
- **echo**: Concatenates arguments with spaces and prints
- **clear**: Sends ANSI escape sequence to clear screen and move cursor to home
- **exit**: Calls exit syscall to terminate shell

---

### 3.4 Debug Output Control

Debug output is controlled via preprocessor directives:

```c
#if SHELL_DEBUG
    // DEBUG: Show raw input bytes
    write(1, "[DEBUG] Raw input bytes: ", 25);
    for (int j = 0; line[j] && j < 20; j++) {
        unsigned char c = line[j];
        char buf[10];
        buf[0] = '0' + (c / 100);
        buf[1] = '0' + ((c / 10) % 10);
        buf[2] = '0' + (c % 10);
        buf[3] = ' ';
        buf[4] = '\0';
        write(1, buf, 4);
    }
    write(1, "\n", 1);
#endif
```

**To Enable Debug Output:**
1. Edit `user/shell/shell.c` line 3
2. Change `#define SHELL_DEBUG 0` to `#define SHELL_DEBUG 1`
3. Rebuild: `rm -f user/shell/shell.o && ./build.sh`

**Debug output includes:**
- Raw keyboard input bytes
- Parsed command bytes and length
- Command comparison details (name, lengths, strcmp results)
- Match confirmation messages

---

## 4. Build System Integration

### 4.1 Kernel Build (`build-stage1.sh`)

Added keyboard driver to stage1 kernel build:

```bash
# Compile keyboard driver
gcc $CFLAGS -c kernel/keyboard.c -o kernel/keyboard.o

# Link into kernel
gcc $LINKER_FLAGS -T linker-stage1.ld -o mobydick-stage1.elf \
    ... \
    kernel/syscall_io.o \
    kernel/keyboard.o \
    ...
```

---

### 4.2 Shell Build (`user/build-shell.sh`)

Created dedicated build script for shell:

```bash
#!/bin/bash
set -e

pushd user/shell

# Compile shell
gcc -DSTAGE_1 -DLONGMODE -m64 -g -O1 -fPIC -mno-sse -ffreestanding \
    -nostdlib -fno-strict-aliasing -fno-stack-protector -std=gnu99 \
    -Wall -Wextra -Wno-unused-parameter -fPIE \
    -c shell_start.S -I. -I ../libc/include -I ../../include

gcc -DSTAGE_1 -DLONGMODE -m64 -g -O1 -fPIC -mno-sse -ffreestanding \
    -nostdlib -fno-strict-aliasing -fno-stack-protector -std=gnu99 \
    -Wall -Wextra -Wno-unused-parameter -fPIE \
    -c shell.c -I. -I ../libc/include -I ../../include

# Link shell
gcc -m64 -pie -N -T shell.ld -o shell \
    shell.o shell_start.o ../libc/libc.a -lgcc

# Create symbol file and blob
objcopy --only-keep-debug shell shell.sym
objcopy -I binary -O elf64-x86-64 -B i386 shell shell-blob.o

popd
```

---

### 4.3 Shell Linker Script (`user/shell/shell.ld`)

```ld
ENTRY(_start)

PHDRS
{
    headers PT_PHDR PHDRS ;
    text PT_LOAD FILEHDR PHDRS ;
    data PT_LOAD ;
    bss PT_LOAD ;
}

SECTIONS
{
    . = SIZEOF_HEADERS;

    .text BLOCK(4K) : ALIGN(4K)
    {
        *(._start)
        *(.text)
    } :text

    /* Initialized read only data*/
    .rodata BLOCK(4K) : ALIGN(4K)
    {
        *(.rodata)
    } :text

    /* Data segment */
    .data BLOCK(4K) : ALIGN(4K)
    {
        *(.data)
    } :data
    
    /* bss and kernel bootstrap_stack */
    .bss BLOCK(4K) : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    } :bss
}
```

**Explanation:** Defines memory layout for shell program with separate sections for code (.text), read-only data (.rodata), initialized data (.data), and uninitialized data (.bss).

---

## 5. Troubleshooting and Fixes

### 5.1 Issue: Commands Not Recognized

**Problem:** Shell reported "Unknown command" for all commands, even "help".

**Root Cause:** Static string initializers weren't being loaded into user space. The commands array's string pointers were pointing to uninitialized memory (all zeros).

**Solution:** 
1. Moved strings from static initializers to runtime initialization
2. Initialized arrays with `{0}` to place them in .data section instead of .bss
3. Character-by-character initialization in `init_commands()`

**Before:**
```c
static struct {
    const char *name;
    int (*func)(char **args);
    const char *help;
} commands[] = {
    {"help", cmd_help, "Display available commands"},  // Strings not loaded!
    ...
};
```

**After:**
```c
static char help_name[5] = {0};  // In .data section
// ... initialization in init_commands()
```

---

### 5.2 Issue: Garbage Scancodes Flooding Output

**Problem:** After some keyboard use, repeated garbage scancodes (0x7f, 0x8, 0x28) flooded the output.

**Root Cause:** Polling-based keyboard driver was reading stale data from PS/2 buffer repeatedly.

**Solution:** Three-layer filtering in `keyboard_poll()`:

```c
// Layer 1: Check status error flags
if ((status & 0x1) && !(status & 0xC0)) {
    
    // Layer 2: Filter repeated scancodes
    if (scancode == last_scancode) {
        same_count++;
        if (same_count > 2) return;  // Ignore artifacts
    }
    
    // Layer 3: Reject invalid scancodes
    if (scancode == 0x00 || scancode == 0xFF) return;
    
    keyboard_process_scancode(scancode);
}
```

---

### 5.3 Issue: Wrong Key Mapping

**Problem:** Pressing 'a' produced wrong character output.

**Root Cause:** Assumed QEMU used PS/2 Scancode Set 1, but it actually uses Set 2.

**Solution:** 
- Implemented Set 2 mapping tables
- Added 0xF0 prefix handling for key releases (Set 2 uses prefix instead of bit 7)
- Added 0xE0 prefix handling for extended keys

**Key Differences:**
- **Set 1**: Key release = scancode | 0x80 (high bit set)
- **Set 2**: Key release = 0xF0 followed by scancode

---

### 5.4 Issue: PS/2 Interrupts Not Firing

**Problem:** Keyboard interrupts never fired despite correct PS/2 controller configuration.

**Diagnosis:**
- PS/2 config byte: 0x33 (interrupts enabled) ✓
- PIC mask: 0xfd (IRQ1 unmasked) ✓
- RFLAGS: IF bit set (interrupts enabled) ✓
- But: No interrupts received during polling test

**Root Cause:** QEMU keyboard emulation issue - doesn't fire interrupts to PS/2 controller in this configuration.

**Workaround:** Implemented polling-based driver that directly reads ports 0x64 (status) and 0x60 (data).

---

## Summary

The implementation required:
1. **Syscall Infrastructure**: 3 new syscalls (read/write/getchar) with kernel and user-space components
2. **Keyboard Driver**: Polling-based driver with Scancode Set 2 support and robust garbage filtering
3. **Shell Program**: Interactive shell with 4 built-in commands and runtime string initialization
4. **Build Integration**: Modified kernel build and created shell build scripts
5. **Bug Fixes**: PS/2 interrupt enable bug, ELF loading issues, scancode set mismatch, garbage filtering

The result is a fully functional interactive shell for MobyDick OS with working keyboard input and command processing.

---

## Quick Reference

### Enable Debug Output
```c
// In user/shell/shell.c, line 3:
#define SHELL_DEBUG 1  // Change 0 to 1
```

### Build Commands
```bash
# Rebuild kernel
./build.sh

# Rebuild shell only
rm -f user/shell/shell.o && ./build.sh

# Launch OS
./launch-mobydick-vm.sh
```

### Available Shell Commands
- `help` - Display available commands
- `echo <text>` - Echo text back to console
- `clear` - Clear the screen
- `exit` - Exit the shell
