# Chapter 1: Introduction

## 1.1 Background and Motivation

Operating systems constitute the foundational software layer upon which all other computing activity depends. Despite over six decades of research and development since the earliest time-sharing systems, the design and construction of operating systems remains one of the most challenging and instructive undertakings in computer science. A central artefact of any operating system is the **shell interface**—the primary mechanism through which a human user issues commands, receives feedback, and interacts with the underlying hardware and software services. The shell mediates between user intent and kernel execution, translating human-readable commands into system call invocations that traverse privilege boundaries, manipulate hardware registers, and manage memory.

This thesis documents the design, implementation, and evaluation of an interactive shell interface for **MobyDick OS**, an experimental x86_64 operating system developed as a university research project. MobyDick OS is not derived from an existing kernel codebase; it is a from-scratch implementation encompassing a two-stage boot process, 64-bit long mode execution, custom memory management with page-table-based address space isolation, a SYSENTER/SYSEXIT-based system call infrastructure, ELF64 binary loading, POSIX-style signal handling, and hardware driver support for the PS/2 keyboard controller, APIC/IOAPIC interrupt controllers, and UART serial communication. The shell interface developed in this work serves as the primary user-facing component of this system, exercising and integrating the full vertical stack from hardware I/O ports through kernel system calls to user-space command processing.

The motivation for this research is threefold. First, the construction of a shell interface for a custom operating system requires the developer to confront, in concrete implementation terms, the fundamental abstractions of systems software: privilege separation between kernel and user modes, system call design and invocation mechanisms, hardware device driver architecture, buffer management for asynchronous I/O, and the execution model for user-space programs. Second, the MobyDick OS codebase presents specific technical challenges—notably, QEMU PS/2 emulation quirks requiring a polling-based keyboard driver workaround, Scancode Set 2 translation complexities, and ELF loader constraints that prevent conventional static string initialisation in user-space programs—that necessitate engineering solutions with broader applicability to systems programming. Third, the resulting system provides an educational and research platform for exploring operating system concepts in a self-contained, comprehensible codebase.

## 1.2 Problem Statement

Developing an interactive shell for a minimal, custom operating system requires solving a set of interdependent problems that span the entire software stack:

1. **System Call Infrastructure**: User-space programs cannot directly access hardware or kernel data structures. A system call interface must be designed and implemented to provide I/O primitives (`read`, `write`, `getchar`) that bridge the privilege boundary between Ring 3 (user mode) and Ring 0 (kernel mode). In MobyDick OS, this requires configuring the SYSENTER/SYSEXIT fast system call mechanism through Model-Specific Registers (MSRs), implementing a syscall dispatch table with function pointer registration (`syscall_tbl[NR_SYSCALLS]`), and creating user-space wrapper macros (`DEFINE_SYSCALL`, `EMIT_SYSENTER_SYSCALL_NAME`) that generate the appropriate inline assembly to load arguments into registers and invoke `SYSENTER`.

2. **Keyboard Input Handling**: An interactive shell requires real-time keyboard input. This involves initialising the Intel 8042 PS/2 controller (data port 0x60, status/command port 0x64), processing raw scancodes through a state machine that tracks extended key prefixes (0xE0), release prefixes (0xF0), and modifier key state (Shift, Ctrl), and translating scancodes to ASCII characters using lookup tables. A further complication arises because QEMU's PS/2 emulation uses Scancode Set 2—which employs prefix bytes for key release rather than the bit-7 toggle of Set 1—and does not reliably deliver PS/2 interrupts via IRQ 1 despite correct IOAPIC configuration, necessitating a polling-based workaround.

3. **User-Space Program Execution**: The shell must execute as a user-space program with its own address space, loaded from an ELF64 Position-Independent Executable (PIE) binary. This requires the kernel to create page tables with appropriate permission flags (ENTRY_RW | ENTRY_USER), identity-map user memory regions starting at `USER_VM_START_ADDR`, load and relocate ELF segments (.text, .rodata, .data, .bss), and transfer control to the program entry point via the `task_switch_and_exec()` mechanism. An additional constraint discovered during development is that the ELF loader does not correctly populate string literals from .rodata into user-space memory, requiring command names and help strings to be initialised character-by-character at runtime.

4. **Command Processing**: The shell must implement a Read-Eval-Print Loop (REPL) that reads user input character-by-character via the `getchar()` system call, provides interactive editing (backspace with visual erase via the VT100 `\b \b` sequence), parses commands into argument vectors by tokenising on whitespace, and dispatches to built-in command handlers through a function-pointer-based command table.

5. **Program Switching**: Beyond simple command execution, the shell must support switching between different user-space programs (init, shell, testio) via an `exec` system call (SYSCALL_EXEC, number 0x2) that frees the current task structure, resets the kernel stack, loads a new ELF binary, and transfers control—a one-way operation from which the calling program does not return.

## 1.3 Research Objectives

The primary objective of this research is to design and implement a functional interactive shell interface for MobyDick OS that demonstrates the integration of kernel-level system call infrastructure, hardware device drivers, and user-space program execution within a custom x86_64 operating system. The specific objectives are:

**Objective 1: Implement a POSIX-like I/O System Call Interface**
Design and implement three I/O system calls—`syscall_read()` (0x10), `syscall_write()` (0x11), and `syscall_getchar()` (0x12)—within the kernel (`kernel/syscall_io.c`), register them in the system call dispatch table (`syscall/syscall.c`), and provide corresponding user-space wrappers (`user/libc/include/syscall_user.h`) that invoke SYSENTER with the correct register conventions.

**Objective 2: Develop a PS/2 Keyboard Driver with Scancode Set 2 Support**
Implement a keyboard driver (`kernel/keyboard.c`) that initialises the 8042 PS/2 controller (`drivers/i8042/i8042.c`), processes Scancode Set 2 byte sequences through a state machine handling make/break codes, extended key prefixes, and modifier keys (Shift, Ctrl), manages a 256-byte ring buffer for producer-consumer decoupling, and incorporates a polling-based input mechanism with garbage scancode filtering as a workaround for QEMU PS/2 interrupt delivery issues.

**Objective 3: Build an Interactive Shell with Built-in Commands**
Create a user-space shell program (`user/shell/shell.c`) implementing a REPL with prompt display, character-by-character input with user-space echo and backspace handling, whitespace-based command parsing supporting up to 16 arguments, semicolon-delimited command chaining, and a table-driven dispatch mechanism for built-in commands: `help` (command listing), `echo` (argument echoing), `exec` (program switching), and `ls` (program listing).

**Objective 4: Enable Program Switching via an Exec System Call**
Design and implement a program switching mechanism comprising a kernel-side `syscall_exec()` function (`kernel/syscall_exec.c`) that maps program identifiers to embedded ELF binary addresses, frees the current task, and loads a new program through `exec_user2()`, and a user-space wrapper (`user/libc/include/syscall_user_exec.h`) providing an `exec_program()` inline function that invokes SYSENTER with syscall number 0x2.

**Objective 5: Evaluate the Implementation**
Assess the shell implementation through functional testing of all built-in commands, measurement of input latency and command execution performance, comparison with reference educational OS shells (xv6, MINIX), and analysis of architectural trade-offs (polling vs. interrupts, kernel-space vs. user-space echo, built-in vs. external commands).

## 1.4 Scope and Limitations

### 1.4.1 Scope

This research encompasses the following:

- **Kernel Infrastructure**: Three I/O system calls (read, write, getchar) and one process management system call (exec), registered in a dispatch table supporting up to `NR_SYSCALLS` entries, invoked via the SYSENTER/SYSEXIT fast system call mechanism.

- **Keyboard Driver**: A complete PS/2 keyboard driver handling Scancode Set 2, modifier keys (Shift, Ctrl with control character generation), a 256-byte ring buffer, and a polling loop with three-layer garbage filtering (status error flag checking, repeated scancode detection, and invalid scancode rejection).

- **Shell Program**: An interactive shell of approximately 468 lines of C, implementing 4 built-in commands, command-line parsing, command chaining via semicolons, user-space character echo and backspace handling, and a compile-time debug output system (`SHELL_DEBUG` and `RUN_AUTO_TESTS` flags).

- **Program Switching**: An exec mechanism supporting three programs (init, shell, testio) compiled into the kernel image as binary blobs, with program identifiers (`PROG_INIT=0`, `PROG_SHELL=1`, `PROG_TESTIO=2`) and graceful fallback to shell on failure.

- **Build System**: Cross-platform build scripts (`build-stage0.sh`, `build-stage1.sh`, `build-shell.sh`) supporting Linux native compilation and macOS cross-compilation via Docker, with user programs compiled as PIE ELF64 binaries and linked into the kernel image via `objcopy`.

- **Target Platform**: x86_64 architecture running under QEMU emulation with a SandyBridge CPU model, 4 GB RAM, and raw disk image boot via GRUB2.

### 1.4.2 Limitations

The current implementation has the following known limitations, each representing a deliberate design decision in the context of an educational/research operating system:

- **Single-Task Execution**: MobyDick OS supports only one user-space task at a time (`extern task_t *user_task`). The `exec` command destroys the current task before loading the next; there is no concurrent process execution, no `fork()` system call, and no scheduler-based multitasking of user programs.

- **Polling-Based Keyboard Input**: Despite correct PS/2 controller initialisation (including IRQ 1 registration via `keyboard_interrupt_init()` and interrupt vector 0x21), QEMU does not reliably deliver keyboard interrupts. The implementation falls back to polling port 0x64/0x60 with a 50,000-iteration delay loop between poll attempts, consuming approximately 95% CPU while waiting for input.

- **No File System**: There is no file system implementation. The `read()` system call supports only `STDIN_FILENO` (fd 0), and `write()` supports only `STDOUT_FILENO` (fd 1) and `STDERR_FILENO` (fd 2). Programs are compiled into the kernel image as binary blobs rather than loaded from disk.

- **No External Commands**: All commands are built-in; there is no fork/exec mechanism for launching separate processes. The `exec` command replaces the current program entirely rather than spawning a child process.

- **Limited Line Editing**: Only backspace is supported. There is no cursor movement (arrow keys), command history, tab completion, or control character handling beyond Ctrl key combinations that generate control codes (Ctrl+A = 0x01, etc.).

- **Runtime String Initialisation**: Due to an ELF loader constraint where string literals in static initialisers are not correctly loaded into user-space memory, all command names and help descriptions in the shell must be initialised character-by-character at runtime in `init_commands()`, placing them in the `.data` section rather than `.rodata`.

- **No Argument Passing to Exec'd Programs**: The `exec_program()` mechanism passes only a program identifier; there is no support for command-line arguments or environment variables in the new program.

## 1.5 System Architecture Overview

MobyDick OS employs a two-stage boot architecture on the x86_64 platform:

**Stage 0** (`kernel/kernel-stage0.c`): A 32-bit kernel loaded by GRUB2 via the Multiboot specification. Stage 0 initialises the GDT and IDT in 32-bit protected mode, probes memory via the Multiboot information structure, decompresses the Stage 1 kernel from a gzip-compressed ELF image embedded in the kernel binary, creates a task structure for the 64-bit kernel, and transitions to long mode via `switch_long()`.

**Stage 1** (`kernel/kernel-stage1.c`): The full 64-bit kernel that performs comprehensive hardware initialisation in the following sequence:

1. **Interrupt Infrastructure**: IDT64 setup, interrupt vector initialisation, and x86 fault handler registration.
2. **Legacy PIC**: Intel 8259A initialisation with vector remapping (master: 0x20, slave: 0x28).
3. **Module/Device Framework**: A FreeBSD-inspired module and bus system for driver registration.
4. **Memory Management**: Page table remapping (identity-mapping up to 4 GiB for APIC support), GDT recreation above the 2 MiB mark, and virtual memory allocator initialisation.
5. **ACPI and APIC**: Advanced Configuration and Power Interface parsing, local APIC and IOAPIC initialisation.
6. **Clock Calibration**: PIT-based CPU/TSC/APIC timer frequency measurement and APIC timer initialisation.
7. **PS/2 Controller**: 8042 controller initialisation with port testing, device detection, and interrupt enable.
8. **Keyboard Driver**: Ring buffer initialisation and interrupt handler registration (IRQ 1 → vector 0x21).
9. **System Calls**: Dispatch table initialisation, SYSENTER MSR configuration, and handler registration.
10. **User-Space Launch**: ELF64 loading, page table creation with user-space mappings, and privilege transition to Ring 3.

The shell executes in user space (Ring 3) with its own page tables. System calls traverse the privilege boundary via SYSENTER, which atomically switches to Ring 0, loads the kernel page table from the `kernel_cr3` variable, and invokes `ksysenter()` in the `.kernel_umem` section—a special code section mapped in both kernel and user address spaces to enable the privilege transition. The return path via `_sysexit` restores the user page table from `user_task->cr3`, loads the user-space return address and stack from registers, and executes the REX.W SYSEXIT instruction (byte sequence `0x48 0x0f 0x35`) to return to Ring 3.

## 1.6 Research Contributions

This research makes the following contributions:

1. **A Complete, Working Shell Implementation for a Custom x86_64 OS**: The shell integrates four system calls (read, write, getchar, exec), a PS/2 keyboard driver with Scancode Set 2 support, and a user-space REPL with command parsing and dispatch—all within a from-scratch kernel that boots via GRUB2, transitions through 32-bit protected mode to 64-bit long mode, and executes user programs in isolated address spaces.

2. **Practical Solutions to QEMU Emulation Issues**: The implementation documents and solves specific QEMU PS/2 emulation problems including non-functional IRQ 1 delivery, Scancode Set 2 mapping requirements (as opposed to the Set 1 assumed by most tutorials), and garbage scancode artifacts from polling. The three-layer filtering strategy (status error flags, repeated scancode detection, invalid scancode rejection) provides a robust workaround applicable to other QEMU-hosted OS development projects.

3. **An ELF Loader Constraint Workaround**: The discovery that string literals in static initialisers are not correctly populated in user-space memory—and the solution of runtime character-by-character initialisation to force placement in the `.data` section—addresses a subtle interaction between the ELF PIE loader, linker script segment definitions, and the page-table-based memory mapping that is likely to be encountered by other educational OS projects.

4. **A Program Switching Mechanism Without Fork**: The `SYSCALL_EXEC` implementation demonstrates task lifecycle management (allocation via zone allocator, ELF loading, page table creation, and task destruction via `task_free()`) without the complexity of the traditional Unix fork/exec model, providing an accessible intermediate step for understanding process management concepts.

5. **Documented Architectural Decisions and Trade-offs**: Each major design decision—polling vs. interrupts, kernel-space vs. user-space echo, built-in vs. external commands, table-based vs. hash-based dispatch, SYSENTER vs. INT 0x80—is grounded in the specific constraints of the implementation and justified with reference to the code.

## 1.7 Thesis Organisation

The remainder of this thesis is organised as follows:

**Chapter 2: Literature Review** examines the theoretical and practical foundations of the work, covering microkernel architecture, the historical evolution of shell interfaces, POSIX system call design, x86 keyboard driver architectures, interrupt-driven vs. polling-based I/O, command processing models, user-kernel space communication mechanisms, and evaluation methodologies for operating system components.

**Chapter 3: Design and Architecture** presents the system design, including the two-stage boot architecture, the system call framework, the keyboard driver design, the shell program structure, and the program switching mechanism. Architectural diagrams illustrate the data flow from keystroke through hardware controller, kernel driver, system call interface, and user-space shell processing.

**Chapter 4: Implementation** provides a detailed account of the implementation, organised by component: the I/O system call handlers (`kernel/syscall_io.c`), the keyboard driver (`kernel/keyboard.c`), the PS/2 controller initialisation (`drivers/i8042/i8042.c`), the shell program (`user/shell/shell.c`), the exec system call (`kernel/syscall_exec.c`), the user-space library wrappers (`user/libc/include/syscall_user.h`), and the build system integration.

**Chapter 5: Evaluation and Testing** presents the evaluation methodology and results, including functional test cases for all built-in commands, performance measurements (input latency, command execution time, boot-to-shell time), a comparative analysis against xv6 and MINIX shell implementations, and a usability assessment based on Nielsen's heuristics.

**Chapter 6: Discussion** analyses the results, discusses the trade-offs inherent in the design decisions, examines the limitations of the current implementation, and identifies lessons learned during development.

**Chapter 7: Conclusion and Future Work** summarises the research contributions, assesses the degree to which the objectives have been met, and outlines future development directions including interrupt-driven keyboard input, external command execution via fork/exec, command history, and filesystem integration.

---

*End of Chapter 1*
