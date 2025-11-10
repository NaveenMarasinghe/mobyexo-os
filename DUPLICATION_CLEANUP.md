# Code Duplication Cleanup

## Problem
The codebase had duplicated kernel source files in two locations:
- `/kernel/` - Main kernel source directory (used by build scripts)
- `/user/libc/include/kernel/` - Should only contain headers for user space

## Solution
Removed all duplicate `.c` and `.S` files from `/user/libc/include/kernel/` directory.

### Files Removed
- `user/libc/include/kernel/switch_64.S` (duplicate of `kernel/switch_64.S`)
- `user/libc/include/kernel/kernel-stage0.c` (duplicate of `kernel/kernel-stage0.c`)
- All other `.c` and `.S` files in `user/libc/include/kernel/`

### Files Kept in `/user/libc/include/kernel/`
- `ktests.h` - Test function declarations needed by user space
- `switch_64.h` - Constants and definitions needed by user space

## Build Process
The build scripts correctly use source files from `/kernel/` directory:
- `build-stage0.sh` compiles from `/kernel/kernel-stage0.c` and `/kernel/switch_64.S`
- `build-stage1.sh` compiles from `/kernel/kernel-stage1.c`

## Result
- No more duplication
- Single source of truth for kernel source files
- User space only has access to necessary header files
- Build process unchanged and correct
