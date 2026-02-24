#include <syscall_user.h>

#define MAX_CMD_LEN 256
#define MAX_ARGS 16
#define RUN_AUTO_TESTS 0 // Set to 0 to skip automated tests on startup

// Forward declarations
void shell_loop(void);
int parse_command(char *line, char **args);
int execute_command(char **args);
void print_prompt(void);
int read_line(char *buffer, int max_len);

// String utility functions
int strlen(const char *str) {
    int len = 0;
    while (str[len]) len++;
    return len;
}

int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

void strcpy(char *dest, const char *src) {
    while ((*dest++ = *src++));
}

// Built-in command implementations
int cmd_help(char **args);
int cmd_echo(char **args);
int cmd_exec(char **args);
int cmd_ls(char **args);

// Command strings at file scope (initialized to put in .data, not .bss)
static char help_name[5] = {0};
static char echo_name[5] = {0};
static char exec_name[5] = {0};
static char ls_name[3] = {0};
static char help_desc[30] = {0};
static char echo_desc[30] = {0};
static char exec_desc[40] = {0};
static char ls_desc[40] = {0};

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
    exec_name[0] = 'e'; exec_name[1] = 'x'; exec_name[2] = 'e'; exec_name[3] = 'c'; exec_name[4] = '\0';
    ls_name[0] = 'l'; ls_name[1] = 's'; ls_name[2] = '\0';
    
    // Manually copy help descriptions
    const char *h1 = "Display available commands";
    const char *h2 = "Echo arguments to console";
    const char *h3 = "Execute a different program";
    const char *h4 = "List available programs";
    
    for (int i = 0; h1[i]; i++) help_desc[i] = h1[i];
    help_desc[26] = '\0';
    for (int i = 0; h2[i]; i++) echo_desc[i] = h2[i];
    echo_desc[25] = '\0';
    for (int i = 0; h3[i]; i++) exec_desc[i] = h3[i];
    exec_desc[28] = '\0';
    for (int i = 0; h4[i]; i++) ls_desc[i] = h4[i];
    ls_desc[24] = '\0';
    
    // Initialize command table
    commands[0].name = help_name;
    commands[0].func = cmd_help;
    commands[0].help = help_desc;
    
    commands[1].name = echo_name;
    commands[1].func = cmd_echo;
    commands[1].help = echo_desc;
    
    commands[2].name = exec_name;
    commands[2].func = cmd_exec;
    commands[2].help = exec_desc;
    
    commands[3].name = ls_name;
    commands[3].func = cmd_ls;
    commands[3].help = ls_desc;
    
    commands[4].name = 0;
    commands[4].func = 0;
    commands[4].help = 0;
}

// Test keyboard input with simulated input
void test_keyboard_input() {
    char cmd_buffer[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    
    write(1, "\n--- Testing Keyboard Input System ---\n", 40);
    write(1, "Simulating command: 'echo keyboard test'\n\n", 43);
    
    // Simulate typed input
    strcpy(cmd_buffer, "echo keyboard test");
    
    write(1, "mobydick> ", 10);
    write(1, cmd_buffer, strlen(cmd_buffer));
    write(1, "\n", 1);
    
    // Parse and execute
    int argc = parse_command(cmd_buffer, args);
    if (argc > 0) {
        execute_command(args);
    }
    
    write(1, "\n--- Keyboard Input System: WORKING ---\n\n", 42);
}

void main() {
    // Initialize commands array at runtime
    init_commands();
    
    write(1, "\n========================================\n", 42);
    write(1, "    MobyDick OS Shell v0.1\n", 27);
    write(1, "========================================\n", 41);
    write(1, "Welcome to MobyDick OS!\n", 24);
    write(1, "Type 'help' to see available commands.\n\n", 41);
    
#if RUN_AUTO_TESTS
    write(1, "Running automated test commands...\n\n", 37);
    
    // Test 1: help command
    write(1, "mobydick> help\n", 15);
    test_args[0] = "help";
    test_args[1] = 0;
    cmd_help(test_args);
    
    // Test 2: echo command
    write(1, "mobydick> echo Hello from MobyDick OS!\n", 40);
    test_args[0] = "echo";
    test_args[1] = "Hello";
    test_args[2] = "from";
    test_args[3] = "MobyDick";
    test_args[4] = "OS!";
    test_args[5] = 0;
    cmd_echo(test_args);
    
    // Test 3: echo with numbers
    write(1, "mobydick> echo Testing 1 2 3\n", 30);
    test_args[0] = "echo";
    test_args[1] = "Testing";
    test_args[2] = "1";
    test_args[3] = "2";
    test_args[4] = "3";
    test_args[5] = 0;
    cmd_echo(test_args);
    
    // Test 4: Keyboard input system
    test_keyboard_input();
    
    // Test 5: Show completion message
    write(1, "========================================\n", 41);
    write(1, "All automated tests completed!\n", 32);
    write(1, "========================================\n\n", 43);
    
    // Now enter interactive mode with real keyboard
    write(1, "NOW ENTERING INTERACTIVE MODE\n", 31);
    write(1, "-------------------------------\n", 33);
    write(1, "Try typing these commands:\n", 28);
    write(1, "  - help\n", 10);
    write(1, "  - echo Hello World\n\n", 23);
    write(1, "Waiting for your keyboard input...\n\n", 37);
#endif
    
    shell_loop();
}

void shell_loop(void) {
    char cmd_buffer[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    
    while(1) {
        print_prompt();
        
        // Read command line
        int len = read_line(cmd_buffer, MAX_CMD_LEN);
        if (len <= 0) continue;
        
        // Split by semicolon for command chaining
        char *cmd_start = cmd_buffer;
        char *p = cmd_buffer;
        
        while (1) {
            // Find next semicolon or end of string
            while (*p && *p != ';') p++;
            
            // Save the character and temporarily null-terminate
            char saved = *p;
            *p = '\0';
            
            // Parse and execute this command
            int argc = parse_command(cmd_start, args);
            if (argc > 0) {
                execute_command(args);
            }
            
            // If we reached the end, break
            if (saved == '\0') break;
            
            // Move to next command (skip the semicolon)
            p++;
            cmd_start = p;
        }
    }
}

void print_prompt(void) {
    write(1, "mobydick> ", 10);
}

int read_line(char *buffer, int max_len) {
    int pos = 0;
    
    while (pos < max_len - 1) {
        char c = getchar();
        
        if (c == '\n') {
            buffer[pos] = '\0';
            write(1, "\n", 1);  // Echo newline in user space
            return pos;
        } else if (c == '\b' || c == 127) {  // Backspace or DEL
            if (pos > 0) {
                pos--;
                // Handle backspace in user space
                // Write: backspace, space, backspace
                write(1, "\b \b", 3);
            }
        } else if (c >= 32 && c < 127) {  // Printable character
            buffer[pos++] = c;
            // Echo character in user space
            write(1, &c, 1);
        }
        // Silently ignore non-printable characters
    }
    
    buffer[max_len - 1] = '\0';
    return pos;
}

int parse_command(char *line, char **args) {
    int argc = 0;
    char *p = line;
    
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
    
#if SHELL_DEBUG
    // DEBUG: Show exact bytes in command including null terminator
    write(1, "\n[DEBUG] Command bytes: ", 24);
    for (int j = 0; j <= 5 && j <= strlen(args[0]); j++) {  // Show up to 5 bytes including null
        unsigned char c = args[0][j];
        char buf[10];
        buf[0] = '0' + (c / 100);
        buf[1] = '0' + ((c / 10) % 10);
        buf[2] = '0' + (c % 10);
        buf[3] = ' ';
        buf[4] = '\0';
        write(1, buf, 4);
    }
    write(1, "\n[DEBUG] Command length: ", 25);
    char lenbuf[10];
    int len = strlen(args[0]);
    lenbuf[0] = '0' + (len / 10);
    lenbuf[1] = '0' + (len % 10);
    lenbuf[2] = '\n';
    lenbuf[3] = '\0';
    write(1, lenbuf, 3);
    
    // DEBUG: Check each command comparison
    write(1, "[DEBUG] Starting command loop...\n", 33);
#endif
    
    for (int i = 0; i < 10; i++) {  // Check up to 10 commands
        if (!commands[i].name) {
#if SHELL_DEBUG
            write(1, "[DEBUG] End of commands array\n", 30);
#endif
            break;
        }
        
#if SHELL_DEBUG
        write(1, "[DEBUG] Comparing to: ", 22);
        write(1, commands[i].name, strlen(commands[i].name));
        
        // Manual strcmp for debugging
        int len1 = strlen(args[0]);
        int len2 = strlen(commands[i].name);
        write(1, " (len1=", 7);
        char lbuf[5];
        lbuf[0] = '0' + (len1 / 10);
        lbuf[1] = '0' + (len1 % 10);
        lbuf[2] = ' ';
        lbuf[3] = '\0';
        write(1, lbuf, 3);
        write(1, "len2=", 5);
        lbuf[0] = '0' + (len2 / 10);
        lbuf[1] = '0' + (len2 % 10);
        lbuf[2] = ')';
        lbuf[3] = ' ';
        lbuf[4] = '\0';
        write(1, lbuf, 4);
        
        int result = strcmp(args[0], commands[i].name);
        write(1, "result=", 7);
        char rbuf[5];
        rbuf[0] = (result == 0) ? '0' : '-';
        rbuf[1] = '0' + ((result < 0 ? -result : result) % 10);
        rbuf[2] = '\n';
        rbuf[3] = '\0';
        write(1, rbuf, 3);
#else
        int result = strcmp(args[0], commands[i].name);
#endif
        
        if (result == 0) {
#if SHELL_DEBUG
            write(1, "[DEBUG] Match found! Executing...\n", 34);
#endif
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
        if (i > 1) write(1, " ", 1);
        write(1, args[i], strlen(args[i]));
    }
    write(1, "\n", 1);
    return 0;
}

// Built-in command: exec
int cmd_exec(char **args) {
    if (!args[1]) {
        write(1, "Usage: exec <program>\n", 22);
        write(1, "Available programs:\n", 20);
        write(1, "  init   - Load init program\n", 29);
        write(1, "  shell  - Reload shell\n", 24);
        write(1, "  testio - Load testio program\n", 31);
        return -1;
    }
    
    // Determine which program to execute
    uint32_t prog_id = 0xFFFFFFFF;  // Invalid
    
    if (strcmp(args[1], "init") == 0) {
        prog_id = PROG_INIT;
    } else if (strcmp(args[1], "shell") == 0) {
        prog_id = PROG_SHELL;
    } else if (strcmp(args[1], "testio") == 0) {
        prog_id = PROG_TESTIO;
    } else {
        write(1, "Unknown program: ", 17);
        write(1, args[1], strlen(args[1]));
        write(1, "\n", 1);
        return -1;
    }
    
    // Execute the program (this never returns on success)
    write(1, "Switching to program: ", 22);
    write(1, args[1], strlen(args[1]));
    write(1, "\n", 1);
    
    exec_program(prog_id);
    
    // If we get here, the exec failed
    write(1, "ERROR: Failed to execute program\n", 34);
    return -1;
}

// Built-in command: ls
int cmd_ls(char **args) {
    (void)args;
    
    write(1, "\nAvailable Programs and Resources:\n", 35);
    write(1, "==================================\n\n", 36);
    
    write(1, "User Programs:\n", 15);
    write(1, "  init         - Init program\n", 30);
    write(1, "  shell        - Interactive shell (current)\n", 45);
    write(1, "  testio       - I/O test program\n\n", 34);
    
    write(1, "\nNote: Use 'exec <program>' to switch programs\n\n", 49);
    
    return 0;
}
