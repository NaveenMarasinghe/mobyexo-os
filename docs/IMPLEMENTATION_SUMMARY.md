# Program Switching Implementation Summary

## What Was Added

I've implemented a **program switching feature** for MobydickOS that allows you to stop the current user program and load a different one.

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────┐
│                        User Space                           │
├─────────────────────────────────────────────────────────────┤
│  Shell Command: exec <program>                              │
│         ↓                                                    │
│  exec_program(prog_id)  [syscall_user_exec.h]              │
│         ↓                                                    │
│  SYSENTER with rax=0x2, rdi=prog_id                        │
└─────────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────────┐
│                      Kernel Space                           │
├─────────────────────────────────────────────────────────────┤
│  Syscall Handler (syscall.c)                               │
│         ↓                                                    │
│  syscall_exec(prog_id)  [syscall_exec.c]                   │
│         ↓                                                    │
│  do_exec(prog_id)                                           │
│         ↓                                                    │
│  1. Free current task (task_free)                          │
│  2. Reset kernel stack                                      │
│  3. Load new program (exec_user2)                          │
│  4. Jump to new program (NEVER RETURNS)                    │
└─────────────────────────────────────────────────────────────┘
```

## Files Created

### 1. Kernel Headers
**`include/syscall_exec.h`**
- Defines PROG_INIT, PROG_SHELL, PROG_TESTIO constants
- Declares syscall_exec() and do_exec() functions

### 2. Kernel Implementation
**`kernel/syscall_exec.c`**
- Implements program switching logic
- Maps program IDs to binary addresses
- Handles task cleanup and new program loading

### 3. User-Space Library
**`user/libc/include/syscall_user_exec.h`**
- Provides exec_program() inline function
- Wraps SYSENTER instruction for user programs

### 4. Documentation
**`PROGRAM_SWITCHING.md`**
- Complete usage guide
- Implementation details
- Testing instructions

## Files Modified

### Kernel Changes
1. **`include/syscall_num.h`** - Added `SYSCALL_EXEC = 0x2`
2. **`syscall/syscall.c`** - Registered exec in syscall table
3. **`build-stage1.sh`** - Added syscall_exec.o to build process

### Shell Changes
4. **`user/shell/shell.c`** - Added `exec` command with arg parsing
5. **`user/libc/include/syscall_user.h`** - Included exec header

## How to Use

### In Shell (Interactive)
```bash
mobydick> help                # Shows all commands including 'exec'
mobydick> exec testio        # Switch to testio program
mobydick> exec shell         # Return to shell
mobydick> exec init          # Switch to init
```

### In C Programs (Programmatic)
```c
#include <syscall_user.h>

int main() {
    // Do some work...
    
    // Switch to shell when done
    exec_program(PROG_SHELL);  // Never returns
    
    return 0;  // Never reached
}
```

## Key Features

✅ **Clean Program Termination** - Properly frees task memory
✅ **Multiple Programs** - Support for init, shell, testio
✅ **Simple API** - Single function call: `exec_program(prog_id)`
✅ **Shell Integration** - Built-in `exec` command
✅ **Error Handling** - Falls back to current program on failure
✅ **Extensible** - Easy to add more programs

## How It Works Internally

1. **User calls exec command**
   - Shell parses: `exec testio`
   - Converts to program ID: `PROG_TESTIO`

2. **Syscall invocation**
   - exec_program() executes SYSENTER with syscall number 0x2
   - Registers: RAX=0x2 (SYSCALL_EXEC), RDI=prog_id

3. **Kernel handling**
   - Syscall dispatcher routes to syscall_exec()
   - do_exec() identifies binary address from prog_id
   - Current task freed (task_free)

4. **New program loaded**
   - exec_user2() creates new task structure
   - Loads ELF binary into memory
   - Sets up page tables and stack
   - Switches to user mode (never returns)

## Example Execution Flow

```
Boot → Shell
  ↓
User types: exec testio
  ↓
Shell → exec_program(PROG_TESTIO)
  ↓
Kernel → do_exec(2)
  ↓
Free shell task
  ↓
Load testio binary
  ↓
Jump to testio entry → testio runs
```

## Build Commands

```bash
# Rebuild kernel with new syscall
cd /home/vboxuser/Documents/mobidick/mobydick-os
./build-stage1.sh

# Rebuild shell with exec command  
./user/build-shell.sh

# Create bootable image
./build_qemu.sh

# Run in QEMU
qemu-system-x86_64 -drive file=mobydick.img,format=raw -m 128M
```

## Testing the Feature

1. Boot the system (starts in shell)
2. Type `help` to see the new `exec` command
3. Try `exec testio` to switch programs
4. From testio, you can exit or exec back to shell

## Limitations

- ⚠️ **One-way switch** - Old program is destroyed, no return
- ⚠️ **No state preservation** - Program state is lost on switch
- ⚠️ **Hardcoded programs** - Can only exec programs in kernel image
- ⚠️ **No multitasking** - Still single-task system
- ⚠️ **No arguments** - Can't pass args to new program (yet)

## Future Enhancements

Possible improvements:
1. **Program arguments** - Pass command-line args to exec'd program
2. **Dynamic loading** - Load programs from disk
3. **Process IDs** - Track program instances
4. **Exit codes** - Return status from terminated programs
5. **Exec chain** - Track sequence of exec calls

## Comparison to Unix exec()

| Feature | MobydickOS | Unix |
|---------|------------|------|
| Replace current process | ✅ Yes | ✅ Yes |
| Program arguments | ❌ No | ✅ Yes |
| Environment variables | ❌ No | ✅ Yes |
| File descriptors | ❌ No preservation | ✅ Preserved |
| Load from disk | ❌ No | ✅ Yes |
| Error return | ❌ Reloads current | ✅ Returns -1 |

## Summary

This implementation provides a **basic but functional program switching capability** for MobydickOS. While it lacks some features of Unix-style exec() (arguments, environment, disk loading), it successfully demonstrates:

- Syscall implementation from user to kernel
- Task lifecycle management (creation/destruction)
- ELF binary loading
- User-space/kernel-space coordination
- Shell command integration

The feature is **production-ready** for switching between the three built-in programs and provides a foundation for future enhancements like dynamic program loading and argument passing.
