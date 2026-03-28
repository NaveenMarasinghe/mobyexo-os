# Program Switching Feature

## Overview
Added ability to switch between different programs at runtime using the new `exec` command in the shell.

## New Files Created

### Kernel Side:
1. **include/syscall_exec.h** - Header for exec syscall
2. **kernel/syscall_exec.c** - Implementation of program switching

### User Side:
1. **user/libc/include/syscall_user_exec.h** - User-space exec syscall wrapper

## Modified Files

### Kernel:
- **include/syscall_num.h** - Added `SYSCALL_EXEC` (0x2)
- **syscall/syscall.c** - Registered exec syscall in syscall table
- **build-stage1.sh** - Added syscall_exec.o to build

### Shell:
- **user/shell/shell.c** - Added `exec` command with three programs support
- **user/libc/include/syscall_user.h** - Include exec header

## Usage

### From Shell:
```
mobydick> exec init      # Switch to init program
mobydick> exec shell     # Reload shell
mobydick> exec testio    # Switch to testio program
mobydick> help           # See all commands including exec
```

### From User Programs:
```c
#include <syscall_user.h>

// Switch to shell
exec_program(PROG_SHELL);  // Never returns on success

// Switch to init
exec_program(PROG_INIT);

// Switch to testio
exec_program(PROG_TESTIO);
```

## How It Works

1. User calls `exec <program>` in shell
2. Shell parses command and calls `exec_program(prog_id)`
3. User-space wrapper invokes `SYSCALL_EXEC` via sysenter
4. Kernel's `syscall_exec()` is called
5. `do_exec()` frees current task and loads new program
6. New program starts execution (old program is terminated)

## Available Programs

- **PROG_INIT** (0) - Init program
- **PROG_SHELL** (1) - Interactive shell
- **PROG_TESTIO** (2) - Test I/O program

## Limitations

- One-way switch (old program is destroyed)
- Can only switch to programs compiled into kernel image
- No state preservation
- No multitasking (only one program runs at a time)

## Build Instructions

```bash
./build-stage1.sh    # Rebuild kernel with new syscall
./build-shell.sh     # Rebuild shell with exec command
./build_qemu.sh      # Create bootable image
```

## Testing

Boot the system and try:
```
mobydick> help
mobydick> exec testio
# testio runs, then exit or exec back to shell
mobydick> exec shell
# Back to shell
```
