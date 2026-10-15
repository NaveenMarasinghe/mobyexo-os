# Chapter 3: Methodology and Implementation

## 3.1 Introduction

This chapter presents the research methodology and the technical implementation of the shell interface developed for MobyDick OS, an experimental x86-64 operating system. The research is grounded in the Design Science Research (DSR) paradigm, which provides a structured and rigorous framework for the design, construction, and evaluation of novel artefacts in information systems and computer science research. The chapter begins by justifying the choice of DSR as the methodological foundation, describes the iterative design cycles followed, and then provides a detailed account of the technical implementation of the artefact itself — encompassing the kernel subsystems, system call interface, keyboard driver, and the user-space shell.

---

## 3.2 Research Methodology: Design Science Research

### 3.2.1 Justification for Design Science Research

Design Science Research (DSR) is a well-established paradigm in information systems and computer science that focuses on the creation and evaluation of purposeful artefacts to solve identified problems (Hevner et al., 2004). Unlike natural science or behavioural science, which seek to describe or predict phenomena, DSR is explicitly prescriptive — it seeks to produce knowledge through the act of building. This makes DSR particularly suited to systems research, where the primary contribution is a functioning system that demonstrates novel design choices and yields generalisable knowledge.

This research investigates a specific and well-defined problem: how to construct a viable interactive shell interface within the tight constraints of a bare-metal, single-task, x86-64 experimental operating system that lacks a standard library, a virtual file system, a process model, or any conventional operating system abstractions. The shell in this context is not merely a utility program but a research artefact that must co-design with the kernel. The construction of the artefact inherently generates theoretical insights about minimal OS design, kernel–user boundary mechanisms, and the tradeoffs involved in realising interactive I/O at the lowest level of system software.

The DSR paradigm is appropriate here for three primary reasons. First, the research problem is one of engineering, not observation — it demands a constructed solution rather than a studied phenomenon. Second, the knowledge contribution arises from the design decisions themselves, from the constraints encountered and the choices made to resolve them. Third, DSR mandates evaluation of the artefact against defined criteria, which provides the rigour necessary for academic credibility.

### 3.2.2 The Design Science Research Framework

The DSR framework used in this research follows the guidelines of Hevner et al. (2004) and the process model proposed by Peffers et al. (2007), which structures DSR into six iterative activities:

1. **Problem Identification and Motivation** — defining the specific research problem and justifying the value of a solution.
2. **Definition of Objectives** — deriving the objectives of the artefact from the problem definition.
3. **Design and Development** — creating the artefact: constructs, models, methods, or instantiations.
4. **Demonstration** — using the artefact to solve one or more instances of the problem.
5. **Evaluation** — observing and measuring how well the artefact supports a solution to the problem.
6. **Communication** — communicating the problem, artefact, and results to relevant audiences.

This thesis report constitutes the communication activity. The remaining activities are described in the subsections below.

### 3.2.3 Problem Identification and Motivation

The problem addressed by this research is the design and implementation of an interactive command-line shell for an OS environment that provides none of the conventional abstractions that shells depend upon. Specifically, MobyDick OS, at the outset of this research, possessed a working 64-bit kernel capable of booting into long mode, initialising interrupt handling, and performing basic memory management, but it provided no user-space process model, no file system, no standard C library, and no standardised mechanism for reading from or writing to the terminal beyond kernel-level debug output functions.

The motivation for solving this problem is twofold. From a practical standpoint, an interactive shell is the most fundamental interface through which the functionality of an OS can be demonstrated and tested. From a research standpoint, the construction of such a shell under these constraints forces design decisions that reveal fundamental principles of OS structure: how a kernel–user boundary should be defined, how I/O must be mediated, how a minimal task model can support interactive programs, and how system calls can be designed for maximum simplicity without sacrificing extensibility.

### 3.2.4 Objectives of the Artefact

Based on the problem definition, the following objectives were derived for the artefact:

- **O1**: Implement a system call interface on x86-64 using the `SYSCALL`/`SYSENTER` mechanism that allows user-space programs to request kernel services.
- **O2**: Implement a keyboard driver that translates PS/2 hardware scancodes into ASCII characters and buffers them in a kernel ring buffer.
- **O3**: Implement I/O system calls (`read`, `write`, `getchar`) that connect the keyboard driver and the VGA text-mode console to the user-space shell.
- **O4**: Implement an ELF loader capable of loading position-independent 64-bit ELF executables into isolated virtual address spaces.
- **O5**: Implement a minimal task structure and a mechanism for switching between user-space programs without requiring a scheduler.
- **O6**: Implement a user-space shell program that provides a command-line interface, command parsing, built-in commands, and the ability to switch to other user-space programs.

### 3.2.5 Design Cycles and Iteration

DSR is inherently iterative. The artefact was developed through three principal design cycles, each addressing a layer of the problem and building upon the results of the previous cycle.

**Cycle 1 — Kernel Foundations and System Call Interface**: This cycle established the core kernel services needed to support any user-space program. This included the initialisation of the interrupt descriptor table (IDT), the programmable interrupt controller (8259A PIC), the APIC and IO-APIC for interrupt routing, a two-stage memory allocator (zone allocator and virtual memory allocator), and the system call entry and dispatch mechanism. The design decision made in this cycle was to use the x86-64 `SYSCALL`/`SYSEXIT` instruction pair rather than a software interrupt (`INT 0x80`), which reflects best practice for 64-bit systems and avoids the overhead of a full interrupt stack frame.

**Cycle 2 — Keyboard Driver and I/O Subsystem**: This cycle addressed the I/O subsystem, focusing specifically on keyboard input. The PS/2 controller (i8042) was initialised, interrupt-driven keyboard input was attempted, and a polling fallback was implemented to resolve reliability issues in the QEMU emulation environment. A ring buffer was designed to decouple the rate of keyboard scanning from the rate of character consumption by the shell. I/O system calls were implemented to make the keyboard buffer and VGA console accessible to user-space programs through a POSIX-inspired interface (`read`, `write`, `getchar`).

**Cycle 3 — ELF Loading, Task Model, and Shell Implementation**: This cycle delivered the user-facing artefact. An ELF-64 binary loader was implemented to parse programme headers and map ELF segments into user-space virtual memory. A minimal task descriptor structure (`task_t`) was designed to encapsulate per-process state including entry address, stack boundaries, CR3 (page table root), and signal delivery information. The `exec` system call was implemented to allow the shell to switch to another embedded binary. Finally, the shell itself was written in C as a freestanding user-space programme with no dependency on any standard library.

---

## 3.3 System Architecture

### 3.3.1 Overview

MobyDick OS employs a layered architecture structured into two privilege domains: kernel space (Ring 0) and user space (Ring 3). The shell artefact spans both domains: the interactive command interpreter resides entirely in user space, while the services it depends upon — keyboard input, console output, programme execution, timer management, and signal delivery — are provided by the kernel through a formally defined system call interface.

Figure 3.1 illustrates the high-level architecture of the system as it pertains to the shell artefact.

```
+----------------------------------------------------------+
|                    User Space (Ring 3)                   |
|  +----------------------------------------------------+  |
|  |              shell (ELF-64 binary)                  |  |
|  |  - Command loop      - Command parser              |  |
|  |  - Built-in commands - exec / ls / echo / help     |  |
|  +---------------------------|------------------------+  |
|                               | System Calls              |
|           (SYSCALL / SYSENTER instruction)                |
+------------------------------|---------------------------+
|                               |                           |
|                    Kernel Space (Ring 0)                  |
|  +---------------------------|------------------------+  |
|  |         System Call Dispatch Table                  |  |
|  |  SYSCALL_READ | SYSCALL_WRITE | SYSCALL_EXEC | ...  |  |
|  +------|--------------|------------|------------------|  |
|         |              |            |                     |
|  +------+--+   +-------+--+  +------+-------+            |
|  | Keyboard|   |  VGA     |  |  ELF Loader  |            |
|  |  Driver |   | Console  |  |  Task Manager|            |
|  +------+--+   +----------+  +--------------+            |
|         |                                                 |
|  +------+------------------------------------------+     |
|  |        Hardware Abstraction Layer               |     |
|  | i8042 PS/2 | 8259A PIC | APIC | i8253 PIT | ... |     |
|  +---------------------------------------------+---+     |
+----------------------------------------------------------+
|                 x86-64 Hardware                          |
+----------------------------------------------------------+
```

*Figure 3.1: High-level architecture of MobyDick OS shell artefact.*

### 3.3.2 Boot Sequence and Kernel Initialisation

The boot sequence of MobyDick OS is divided into two stages. Stage 0 is a minimal 16-bit real-mode bootloader responsible for loading the Stage 1 kernel image from a flat binary image and transitioning the CPU to 64-bit long mode. The long-mode entry point is defined in `boot_64.S`, where the bootstrap stack is allocated, segment registers are initialised, and control is transferred to `kernel_main()`.

```asm
_start:
    leaq    stack_top(%rip), %rsp
    movq    %rsp, %rbp
    callq   set_segment_regs
    callq   kernel_main
```

Stage 1 kernel initialisation, implemented in `kernel-stage1.c`, proceeds through a well-defined sequence: interrupt vector setup, early serial console initialisation, 8259A PIC remapping (IRQ 0–7 to vectors 0x20–0x27, IRQ 8–15 to 0x28–0x2F), startup module initialisation, memory remapping to cover the full 32-bit physical address space (required for APIC register access at `0xFEE00000`), ACPI table parsing, APIC and IO-APIC initialisation, clock calibration using the 8253 PIT, PS/2 controller initialisation, keyboard initialisation, and finally the loading and execution of the shell binary via `launch_user()`.

---

## 3.4 System Call Interface

### 3.4.1 Design Rationale

The system call interface is the most critical boundary in the OS architecture. All interaction between the shell and the kernel must pass through this interface. The design requirements were: low overhead, extensibility, and correctness in a 64-bit long mode environment. The x86-64 `SYSCALL` instruction was chosen over `INT n` software interrupts because it avoids the full interrupt stack frame overhead and is the convention adopted by all major 64-bit operating systems.

The system call numbering scheme was designed to group calls by functional category:

| Category        | System Call            | Number  |
|-----------------|------------------------|---------|
| Process Control | `SYSCALL_EXIT`         | `0x00`  |
| Process Control | `SYSCALL_SIGNAL_RETURN`| `0x01`  |
| Process Control | `SYSCALL_EXEC`         | `0x02`  |
| I/O             | `SYSCALL_READ`         | `0x10`  |
| I/O             | `SYSCALL_WRITE`        | `0x11`  |
| I/O             | `SYSCALL_GETCHAR`      | `0x12`  |
| Timer           | `SYSCALL_TIMER_CREATE` | `0x20`  |
| Timer           | `SYSCALL_TIMER_SETTIME`| `0x21`  |
| Timer           | `SYSCALL_TIMER_GETTIME`| `0x22`  |
| Context         | `SYSCALL_SYSV_SETCONTEXT`| `0x30`|
| Diagnostic      | `SYSCALL_FOO`          | `0x64`  |

*Table 3.1: System call numbering scheme.*

The grouping of system call numbers into functional categories (process control at `0x00`, I/O at `0x10`, timers at `0x20`, context management at `0x30`) provides room for future expansion within each category without disrupting the numbering of established calls. This is consistent with the extensibility objective of the DSR methodology.

### 3.4.2 Kernel-Side Dispatch

The system call handler is registered through the module initialisation framework. On `SYSCALL` entry from user space, the CPU saves the return address in `RCX` and the RFLAGS in `R11`, then jumps to the kernel-level handler registered in the `LSTAR` MSR. The handler saves caller-saved registers, reads the system call number from `RAX`, and dispatches to the appropriate kernel function through a table lookup. The `__attribute__((optimize("-O0")))` attribute is applied to the handler to prevent the compiler from reorganising register-sensitive code paths:

```c
int sysenter_syscall_handler(void *regs) __attribute__((optimize("-O0")));
```

This design decision was motivated by the difficulty of maintaining correct register state across function call boundaries in the context of a custom calling convention imposed by the `SYSCALL` instruction.

### 3.4.3 User-Space Stub Interface

User-space programmes access the kernel through a thin stub layer defined in `<syscall_user.h>`. Each stub encapsulates the register setup and the `SYSCALL` or `INT` instruction. The shell binary is compiled as a freestanding ELF-64 position-independent executable (PIE) that links against this stub library. No libc dependency exists; string utility functions such as `strlen`, `strcmp`, and `strcpy` are implemented directly in the shell source.

The design of writing system call stubs without any libc dependency was a deliberate constraint imposed by the research context. This constraint ensures that the artefact demonstrates the minimum viable OS interface without hidden complexity contributed by a standard library.

---

## 3.5 Keyboard Driver

### 3.5.1 PS/2 Controller Initialisation

The keyboard driver is built upon the Intel 8042 PS/2 controller, accessed through I/O ports `0x60` (data) and `0x64` (status/command). The i8042 driver, located in `drivers/i8042/`, performs the following initialisation sequence: disable both PS/2 ports, flush the output buffer, read and modify the controller configuration byte to enable interrupts and disable translation, perform a controller self-test, perform a port self-test, and re-enable the port. This sequence follows the PS/2 initialisation procedure described in the OSDev community specification.

A significant implementation challenge was encountered in the QEMU emulation environment: the PS/2 interrupt (IRQ 1, mapped to vector `0x21` after 8259A remapping) did not fire reliably in all QEMU configurations. This is a known issue in QEMU's i8042 emulation that stems from the timing of device readiness relative to the guest OS's interrupt mask configuration. The resolution adopted was a hybrid approach: the keyboard interrupt handler is registered and enables interrupt-driven input when functioning correctly, but the `keyboard_buffer_getchar()` function also polls the i8042 status register directly when the ring buffer is empty:

```c
char keyboard_buffer_getchar(void) {
    while (kbd_count == 0) {
        keyboard_poll();  // fallback polling when interrupt not available
    }
    // ... consume from ring buffer
}
```

This hybrid design ensures correct operation on both real hardware and QEMU without requiring the caller to be aware of the underlying input mechanism.

### 3.5.2 Scancode Translation

The keyboard driver maintains two 128-entry lookup tables mapping Set 2 PS/2 scancodes to ASCII characters: one for unshifted keys and one for shift-modified keys. The use of Set 2 scancodes is motivated by QEMU's default emulation behaviour: QEMU presents Set 2 scancodes to the guest OS, which differs from the Set 1 scancodes historically used by IBM PC hardware. The lookup tables cover the full printable ASCII range including digits, punctuation, and the special characters `\n`, `\t`, and `\b`:

```c
static const char scancode_to_ascii[128] = {
    /* 0x00-0x0F */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '\t', '`', 0,
    /* 0x10-0x1F */ 0, 0, 0, 0, 0, 'q', '1', 0, 0, 0, 'z', 's', 'a', 'w', '2', 0,
    /* ... */
};
```

Modifier key state (Shift and Ctrl) is tracked in module-level variables `shift_pressed` and `ctrl_pressed`, updated on key-down and key-up scancode events. The key-up event is identified by the `0xF0` break code prefix.

### 3.5.3 Ring Buffer

The keyboard input ring buffer is implemented as a circular buffer of `KEYBOARD_BUFFER_SIZE` bytes, with separate read and write indices and an element count. The ring buffer decouples the rate at which the keyboard generates scancodes from the rate at which the shell consumes characters, preventing scancode loss during burst typing. The buffer provides two operations: `keyboard_buffer_putchar()`, called from the interrupt handler or polling routine to enqueue a character, and `keyboard_buffer_getchar()`, called from the `SYSCALL_GETCHAR` handler to dequeue a character with blocking semantics.

---

## 3.6 Memory Management

### 3.6.1 Virtual Memory Layout

MobyDick OS uses a two-region virtual memory layout. The kernel is identity-mapped in the lower portion of the 64-bit address space, covering the first 2 GiB of physical memory. User-space programmes are loaded at a separate base address above this region, with a fixed-size stack allocated immediately below the ELF image base:

```
user image base = task->image_base_addr + (PAGE_SIZE × STACK_SIZE)
```

In long mode, `STACK_SIZE` is defined as 1 (one 2 MiB huge page), reflecting the use of 2 MiB pages for the user address space to reduce page table overhead. The use of a fixed allocation layout — rather than a dynamic heap — simplifies the implementation significantly while remaining adequate for the single-task constraint of the current architecture.

### 3.6.2 Zone Allocator

Kernel objects such as task descriptors and memory segment descriptors are allocated from fixed-size zone allocators (`zone_t`). A zone allocator is a slab-like allocator that maintains a free list of fixed-size objects, providing O(1) allocation and deallocation with zero external fragmentation within the zone. Two zones are created at kernel startup:

- `task_z`: allocates `task_t` structures (one active at any time)
- `segment_z`: allocates `segment_t` structures (one per ELF loadable segment)

The zone allocator is backed by the kernel's power-of-two allocator (`kmalloc`), which in turn manages the kernel heap region defined between the `kstart` and `kend` linker symbols.

### 3.6.3 Page Table Management

Page table management uses a recursive 4-level paging structure (PML4 → PDPT → PD → PT). The `id_map_range()` function identity-maps a contiguous range of physical pages using 2 MiB huge pages where possible. The `map_page()` function maps an individual 4 KiB page. These functions are used by the ELF loader to map user-space segments and by the page fault handler to lazily allocate pages on demand.

---

## 3.7 ELF Loader and Task Management

### 3.7.1 ELF Binary Format

User-space programmes, including the shell, are compiled as 64-bit ELF executables with position-independent code (PIC). The ELF-64 header identifies the target ISA (`EM_X86_64`), the binary type (`ET_EXEC` or `ET_DYN`), and the entry point virtual address. The programme header table lists the loadable segments (`PT_LOAD`) with their virtual addresses, file offsets, sizes, and permission flags.

The ELF loader (`abi/elf64.c`) performs the following operations:

1. Validate the ELF magic number (`0x7F 'E' 'L' 'F'`) and class (64-bit).
2. Iterate over programme header entries to identify `PT_LOAD` segments.
3. For each loadable segment, allocate pages in the task's virtual address space and copy the segment data from the embedded binary image.
4. Record the entry point address in `task->entry_addr`.
5. Locate the `syscall_sysexit` and `signal_sysexit` symbols used for system call return and signal delivery.

The binary images for user-space programmes (`init`, `shell`, `testio`) are embedded directly into the kernel image using the linker's `INCBIN`-equivalent mechanism, making them accessible as global symbols (`_binary_shell_start`, etc.). This approach eliminates the need for a file system and is appropriate for the research scope of this work.

### 3.7.2 Task Descriptor

The `task_t` structure is the central data structure for managing a user-space programme. It encapsulates all state necessary to execute, suspend, and resume a task:

```c
struct __task__ {
    size_t   nr_segments;           // Number of loaded ELF segments
    addr_t   entry_addr;            // Programme entry point
    addr_t   stack_top;             // Top of user stack
    addr_t   stack_bot;             // Bottom of user stack
    addr_t   syscall_sysexit_stack; // Stack pointer for SYSEXIT return
    addr_t   syscall_sysexit_addr;  // Return address for SYSEXIT
    addr_t   signal_sysexit_stack;  // Stack pointer for signal delivery return
    addr_t   signal_sysexit_addr;   // Return address for signal delivery
    addr_t   image_base_addr;       // Base of virtual address space
    addr_t   elf_base_addr;         // Start of ELF segments
    uint64_t cr3;                   // Page table root (PML4 physical address)
    uint8_t  pg_flags;              // Paging configuration flags
    uint64_t utmr_count;            // User timer counter
    utimer_map utmrs;               // POSIX timer map (by user timer ID)
    ktimer_map ktmrs;               // Kernel timer map
    uint32_t pending_signal;        // Pending signal bitmask
    LIST_HEAD(,__segment__) seg_list; // Loaded segment list
};
```

The separation of `syscall_sysexit_stack`/`addr` from `signal_sysexit_stack`/`addr` reflects the distinct return paths used for normal system call completion and signal delivery — a design choice that enables asynchronous signal delivery without corrupting the system call return state.

### 3.7.3 Programme Switching via exec

The single-task architecture of MobyDick OS does not require a scheduler. Programme switching is performed synchronously: when the shell issues the `SYSCALL_EXEC` system call with a programme identifier, the kernel frees the current task's resources, resets the kernel stack pointer, and calls `exec_user2()` to load and start the new programme. The use of inline assembly to reset the kernel stack ensures that the previous task's stack frame is cleanly discarded:

```c
__asm__ __volatile__ (
    "movq %0, %%rsp\n"      // Reset kernel stack
    "movq %1, %%rdi\n"      // Pass img_addr as first argument
    "callq exec_user2\n"    // Load and execute new programme
    :
    :"m"(st_addr), "r"(img_addr)
    :"rdi"
);
```

This design choice prioritises simplicity and correctness over generality. The absence of a scheduler is an explicit architectural decision: MobyDick OS is a single-task OS by design for the current research phase, and introducing scheduling complexity would obscure the clarity of the kernel–user boundary mechanisms under study.

---

## 3.8 Shell Implementation

### 3.8.1 Architecture of the Shell

The shell (`user/shell/shell.c`) is a freestanding C programme that runs in Ring 3 user space. It has no dependency on any external library. All string operations (`strlen`, `strcmp`, `strcpy`) are implemented inline. All terminal I/O is performed through the `write()` and `getchar()` system call stubs. The shell is compiled with `gcc -ffreestanding -nostdlib -fPIC` and linked against the kernel-provided system call stub library.

The shell is structured into four principal components:

1. **Initialisation** (`init_commands()`): Populates the command dispatch table at runtime to avoid reliance on BSS zero-initialisation or global constructor semantics that are not guaranteed in a freestanding environment.
2. **Main loop** (`shell_loop()`): Repeatedly displays the prompt, reads a line of input, splits the line on semicolons to support command chaining, and dispatches each command.
3. **Input handling** (`read_line()`): Reads characters one at a time using `getchar()`, echoes printable characters, handles backspace (`\b` / DEL) with terminal cursor correction, and returns the completed line.
4. **Command dispatch** (`execute_command()`): Performs a linear search through the command table for a name match and invokes the associated handler function.

### 3.8.2 Command Table Design

The command table is a statically allocated array of structures, each holding a pointer to the command name string, a pointer to the handler function, and a pointer to the help description string:

```c
struct {
    char *name;
    int (*func)(char **args);
    char *help;
} commands[10];
```

String literals cannot be used directly as initialisers in a freestanding environment where the BSS and data segment layout cannot be assumed to follow the host C runtime conventions. Therefore, command name strings are stored in dedicated static arrays and populated character by character in `init_commands()`. This approach, while verbose, guarantees correct string placement in the `.data` segment regardless of the OS loader's behaviour with respect to string literal relocation.

### 3.8.3 Built-in Commands

The shell implements four built-in commands:

**`help`** — iterates the command table and prints each command's name and description. This command provides a self-describing interface consistent with the expectation of minimal OS usability.

**`echo`** — writes its arguments to standard output separated by spaces, followed by a newline. This command serves both as a user utility and as a diagnostic tool during development.

**`exec <programme>`** — translates a human-readable programme name (`init`, `shell`, `testio`) to a numeric programme identifier and invokes the `exec_program()` system call stub. The numeric identifiers are defined as constants (`PROG_INIT`, `PROG_SHELL`, `PROG_TESTIO`) shared between user space and the kernel through the system call header. The `exec` command allows the shell to function as a rudimentary programme launcher.

**`ls`** — lists the available user-space programmes and resources. In the absence of a file system, this command is statically coded to display the embedded binary programmes known at link time.

### 3.8.4 Command Chaining

The shell supports sequential command chaining using the semicolon (`;`) delimiter. The input line is scanned for semicolons; each segment between delimiters is null-terminated in place and dispatched as an independent command:

```c
while (*p && *p != ';') p++;
char saved = *p;
*p = '\0';
int argc = parse_command(cmd_start, args);
if (argc > 0) execute_command(args);
if (saved == '\0') break;
p++;
cmd_start = p;
```

This feature adds expressiveness to the shell without introducing subshell semantics or pipeline complexity, which would require multi-task support.

### 3.8.5 Input Parsing

The `parse_command()` function tokenises the input line by whitespace (space and tab). Arguments are extracted in-place by replacing delimiter characters with null bytes, leaving `args[i]` as a pointer into the original buffer. This zero-copy tokenisation approach is standard for minimal shell implementations and is efficient in a memory-constrained environment where dynamic allocation is undesirable in user space.

An optional compile-time debug mode (`SHELL_DEBUG`) emits byte-by-byte diagnostic output for each input character and each command comparison. This facility was instrumental during development for diagnosing scancode translation errors and argument parsing edge cases.

---

## 3.9 Signal Handling

The MobyDick OS kernel implements a basic signal delivery mechanism to support the detection and reporting of exceptional conditions such as segmentation faults (`SIGSEGV`). Signal delivery is triggered by the page fault handler when a user-space access violation is detected. The kernel invokes `signal_deliver()` with the signal number and the desired exit mechanism (`KEXIT_IRET` or `KEXIT_SYSEXIT`).

Signal delivery in 64-bit long mode is implemented using an `IRETQ` sequence that transitions from Ring 0 to Ring 3 at the registered `signal_sysexit_addr` in the user-space image. The kernel constructs a synthetic interrupt return frame on the signal stack and jumps to the signal handler entry point. The `__section(".kernel_umem")` annotation on the signal delivery functions ensures they are mapped into user-accessible memory:

```c
void __section(".kernel_umem") signal_iret(uint16_t signum) {
    __asm__ __volatile__ (
        "cli\n"
        "movq %4, %%rdi\n"
        "pushq %0\n"  // DS
        "pushq %3\n"  // signal stack
        // ... build IRETQ frame
        "iretq"
        ...
    );
}
```

This mechanism enables the shell to register signal handlers for runtime error recovery, a capability that will be central to the robustness evaluation described in Chapter 4.

---

## 3.10 Build System and Toolchain

The artefact is built using a GNU Make-based build system with separate build scripts for each component. The kernel is compiled with `gcc -m64 -mcmodel=large -ffreestanding -nostdlib -O2` and linked with a custom linker script (`linker-stage1.ld`) that specifies the section layout, embeds the user-space binary images, and places linker symbols for the kernel start, end, DMA boundary, and user memory region.

User-space programmes are compiled separately with `gcc -m64 -ffreestanding -nostdlib -fPIC -O2` and linked with a per-programme linker script (`shell.ld`) that positions the programme at its expected virtual address. The resulting ELF binaries are embedded into the kernel image using `ld --format binary`, making them accessible as raw byte arrays to the ELF loader.

The complete system is tested using the QEMU x86-64 system emulator with the `-cpu qemu64` target, which provides an accurate representation of a 64-bit PC without requiring physical hardware. QEMU's `-serial stdio` option redirects the serial port to the host terminal, allowing kernel debug output to be captured alongside the shell interaction in the same terminal session. The Bochs emulator is also supported through `bochs.rc` for configurations requiring more accurate hardware emulation.

---

## 3.11 Summary

This chapter has described the Design Science Research methodology applied to the development of the MobyDick OS shell artefact, and has provided a detailed technical account of the implementation across all relevant subsystems. The research proceeded through three iterative design cycles — kernel foundations, I/O and keyboard driver, and ELF loading with shell implementation — each producing a tested component and informing the design of subsequent cycles.

The key design contributions identified through this implementation are:

1. A minimal, extensible system call interface based on the x86-64 `SYSCALL`/`SYSEXIT` mechanism with a categorised numbering scheme.
2. A hybrid interrupt-driven and polling keyboard driver that functions correctly in both real hardware and QEMU emulation environments.
3. A zero-copy command parser and a runtime-initialised command table that operates correctly in a freestanding environment without BSS or relocation guarantees.
4. A `SYSCALL_EXEC` mechanism that achieves programme switching without a scheduler by explicitly resetting the kernel stack and re-entering the ELF loader.
5. A `IRETQ`-based signal delivery mechanism that enables asynchronous exception reporting to user-space signal handlers.

The evaluation of these design contributions against the objectives defined in Section 3.2.4 is presented in Chapter 4.

---

## References

Hevner, A. R., March, S. T., Park, J., & Ram, S. (2004). Design science in information systems research. *MIS Quarterly*, 28(1), 75–105.

Peffers, K., Tuunanen, T., Rothenberger, M. A., & Chatterjee, S. (2007). A design science research methodology for information systems research. *Journal of Management Information Systems*, 24(3), 45–77.
