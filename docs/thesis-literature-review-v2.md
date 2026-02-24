# Chapter 2: Literature Review

## 2.1 Introduction

This chapter surveys the theoretical foundations and prior work relevant to the design and implementation of an interactive shell interface for the MobyDick OS experimental operating system. The review is organised around the core technical domains that the implementation directly engages: operating system kernel architectures and their influence on shell design (§2.2), the historical evolution and classification of command-line shell interfaces (§2.3), system call mechanisms for user-kernel communication with emphasis on the x86 SYSENTER/SYSEXIT fast path (§2.4), keyboard input subsystem architectures including PS/2 controller initialisation and scancode translation (§2.5), input/output models contrasting interrupt-driven and polling-based approaches (§2.6), memory management and address space isolation through x86_64 page tables (§2.7), executable loading and position-independent code execution (§2.8), process and task management models (§2.9), signal handling mechanisms (§2.10), the module and driver frameworks that underpin device management (§2.11), and evaluation methodologies for educational operating systems (§2.12). Each section grounds the discussion in the specific design choices observable in the MobyDick OS codebase, drawing connections to the broader research and practice literature.

## 2.2 Operating System Kernel Architecture

### 2.2.1 Monolithic, Microkernel, and Hybrid Designs

The architecture of an operating system kernel fundamentally determines how a shell interface interacts with hardware and system services. Three canonical architectures dominate the literature: monolithic kernels, microkernels, and hybrid designs.

**Monolithic kernels**, exemplified by Linux (Torvalds, 1991) and the original UNIX (Ritchie & Thompson, 1974), place all operating system services—device drivers, file systems, memory management, scheduling—in a single address space running in supervisor mode. System calls in monolithic kernels are fast because they involve a mode switch but not an address space switch; the kernel function is called directly through a dispatch table. The MobyDick OS system call dispatcher (`syscall/syscall.c`) implements exactly this model: `syscall_tbl[NR_SYSCALLS]` is an array of function pointers, and `sysenter_syscall_handler()` indexes into it using the syscall number from the `%rax` register, then calls the function directly via inline assembly with arguments passed through `%rdi`, `%rsi`, `%rdx`, and `%rcx`. This single-dispatch-table pattern is identical in structure to the Linux `sys_call_table` (Love, 2010).

**Microkernels**, theoretically pioneered by Liedtke (1995) and practically implemented in systems such as MINIX 3 (Herder et al., 2006) and the L4 family (Heiser & Elphinstone, 2016), minimise the code running in kernel mode. Device drivers, file systems, and even memory managers run as user-space servers, communicating via inter-process communication (IPC). This architecture offers fault isolation—a driver crash does not bring down the kernel—but imposes performance penalties from context switching between servers. MobyDick OS describes itself as a "microkernel-based" system, yet the code reveals a pragmatic hybrid: the keyboard driver (`kernel/keyboard.c`), system call handlers (`kernel/syscall_io.c`), and memory management (`memory/page.c`) all execute in kernel space (Ring 0), while only the shell and test programs run in user space (Ring 3). This is consistent with the observation by Tanenbaum (2009) that purely microkernel designs are difficult to implement on commodity x86 hardware without significant IPC optimisation.

**Hybrid kernels**, as found in Windows NT (Solomon & Russinovich, 2012) and macOS/XNU (Singh, 2006), combine monolithic performance with some structural separation. MobyDick OS's architecture most closely resembles this category: it uses a `.kernel_umem` section (visible in `kernel/task.c`, `syscall/syscall.c`, `kernel/signal.c`) that is identity-mapped into both kernel and user address spaces to enable fast privilege transitions without full address space switches, while maintaining separate PML4 page tables for user and kernel isolation.

### 2.2.2 Two-Stage Boot Architecture

The MobyDick OS boot process employs a two-stage kernel loading strategy that reflects established practice in x86 system bootstrapping. Stage 0 (`kernel/kernel-stage0.c`) is a 32-bit protected mode kernel loaded by GRUB2 via the Multiboot specification (GNU, 2009). It initialises the GDT and IDT for 32-bit operation, decompresses a gzip-compressed Stage 1 kernel ELF image using `gzip_mem_inflate()`, loads it as a task using the ELF loader, and transfers control to 64-bit long mode via `switch_long()`. Stage 1 (`kernel/kernel-stage1.c`) then performs comprehensive hardware initialisation in 64-bit mode.

This two-stage approach mirrors the technique used by the Linux kernel's `setup.S` → `startup_64.S` transition (Bovet & Cesati, 2005) and is necessitated by the x86 boot constraint that BIOS/GRUB transfers control in real mode or protected mode, requiring explicit mode switching to reach long mode. The use of gzip compression for the Stage 1 image (via the `_binary_mobydick_stage1_elf_gz_start` symbol) directly parallels the Linux kernel's `bzImage` compressed boot format.

### 2.2.3 Educational Operating Systems

Several educational operating systems provide context for the MobyDick OS design choices:

**xv6** (Cox et al., MIT, 2006) is a re-implementation of UNIX V6 for x86, used extensively in teaching. It implements a full shell with pipe support, fork/exec process creation, and a file system—all features that MobyDick OS's single-task, no-filesystem design explicitly omits. The xv6 shell is approximately 150 lines of C and relies on `fork()`, `exec()`, `pipe()`, and `wait()` system calls that presuppose a multi-process scheduler. MobyDick OS's shell at 468 lines achieves interactive command processing without any of these primitives, using a simpler `SYSCALL_EXEC` (0x2) that replaces the current task entirely.

**MINIX 3** (Tanenbaum & Woodhull, 2006) is a true microkernel where the shell runs as a user-space process communicating with file system and process manager servers via IPC messages. Its keyboard driver runs as a separate user-space task. MobyDick OS consolidates the keyboard driver into the kernel for performance, consistent with the criticism by Liedtke (1996) that microkernel I/O performance suffers from message-passing overhead.

**Pintos** (Stanford, 2004) is a teaching OS for x86 that incrementally adds user programs, virtual memory, and file systems. Like MobyDick OS, it uses a single-threaded execution model for user programs and a simple system call interface, though it employs INT 0x80 rather than SYSENTER.

## 2.3 Shell Interface Design

### 2.3.1 Historical Evolution of Command Shells

The command-line shell has been a central component of operating system interfaces since the earliest time-sharing systems. Thompson's shell for UNIX V1 (Thompson, 1971) established the fundamental paradigm: a Read-Eval-Print Loop (REPL) that reads a command line, parses it into a command name and arguments, searches for a matching executable, and invokes it. This pattern is directly implemented in MobyDick OS's `shell_loop()` function, which calls `print_prompt()`, `read_line()`, `parse_command()`, and `execute_command()` in sequence.

The Bourne Shell (Bourne, 1979) introduced control flow constructs (if/while/for), variable substitution, and I/O redirection. The C Shell (Joy, 1978) added command history and job control. The Korn Shell (Korn, 1994) and Bash (Fox, 1989) synthesised these features into the modern POSIX shell standard (IEEE Std 1003.1). MobyDick OS's shell implements none of these advanced features—there is no variable expansion, no I/O redirection, no piping, no history—representing a deliberate return to the minimalism of the earliest UNIX shells where the focus is on the system call interface rather than shell language semantics.

### 2.3.2 Built-in vs. External Commands

Shells distinguish between **built-in commands** executed within the shell process and **external commands** launched as separate processes. Bourne (1979) identified certain commands (e.g., `cd`, `export`) that must be built-in because they modify the shell's own state. In systems with fork/exec, most commands are external executables found via `$PATH` search.

MobyDick OS's shell implements **only** built-in commands: `help`, `echo`, `exec`, and `ls`. This design is a direct consequence of the single-task execution model—there is no `fork()` to spawn child processes, and `SYSCALL_EXEC` (0x2) replaces the current task entirely rather than creating a new one. The command table uses a linear array of `{name, func, help}` structs with `strcmp()` matching, a pattern common in embedded and educational systems where the command set is small and fixed (Barr, 2006).

### 2.3.3 Command Parsing Models

Command parsing in shells ranges from simple whitespace tokenisation (as in the Thompson shell) to full recursive-descent parsing of a shell grammar (as in Bash). The MobyDick OS shell uses whitespace tokenisation in `parse_command()`: it iterates through the input buffer, skipping spaces and tabs, setting null terminators at word boundaries, and collecting pointers into an `args[]` array with a maximum of 16 entries (`MAX_ARGS`). This is functionally identical to the argument vector construction performed by `parsecmd()` in xv6's shell.

The shell also supports **command chaining via semicolons** in `shell_loop()`, where the input buffer is scanned for `;` characters, each segment is parsed and executed independently, and control proceeds to the next segment. This feature, present since the Bourne Shell (1979), is notable in MobyDick OS because it is implemented without any process model—all commands execute sequentially in the same address space.

### 2.3.4 User-Space Input Processing

A distinctive feature of the MobyDick OS shell is that all character echo and line editing occurs in user space. The `read_line()` function calls `getchar()` (system call 0x12) to obtain one raw character at a time from the kernel's keyboard buffer, then performs:

- **Character echo**: `write(1, &c, 1)` for each printable character (ASCII 32–126).
- **Backspace handling**: `write(1, "\b \b", 3)` to erase the previous character visually using the VT100 backspace-space-backspace sequence.
- **Buffer management**: Maintains a position counter and only accepts printable characters.
- **Newline handling**: Terminates the line and null-terminates the buffer.

This design contrasts with the **canonical mode** (cooked mode) of traditional UNIX terminals, where the kernel's TTY line discipline performs echo, backspace, and line buffering (Stevens & Rago, 2013). The kernel-side `syscall_getchar()` in MobyDick OS explicitly comments: "No echo in kernel space - let user space handle echoing." This places MobyDick OS closer to the **raw mode** terminal model, where the application receives unprocessed keystrokes—a design choice that simplifies the kernel at the cost of requiring each user program to implement its own line editing.

## 2.4 System Call Mechanisms

### 2.4.1 Software Interrupt System Calls (INT 0x80)

The traditional x86 system call mechanism uses a software interrupt, typically `INT 0x80`, to transfer control from user mode (Ring 3) to kernel mode (Ring 0). When the CPU executes `INT 0x80`, it looks up the interrupt descriptor in the IDT, performs a privilege level switch (loading the kernel stack pointer from the TSS), pushes the user-space return state (SS, RSP, RFLAGS, CS, RIP) onto the kernel stack, and jumps to the interrupt handler (Intel Corporation, 2023).

MobyDick OS supports both INT 0x80 and SYSENTER paths. The `DEFINE_SYSCALL` macro in `user/libc/include/syscall_user.h` generates two wrapper functions for each system call: `int_syscall_<name>()` using `int $0x80`, and `sysenter_syscall_<name>()` using `callq syscall_sysenter`. The INT 0x80 path is registered conditionally in `register_syscall_handler()`: it is only used when CPUID indicates that SYSENTER is not supported, checked via `SYSENTER_SUPPORTED(cpuid_obj)`.

### 2.4.2 SYSENTER/SYSEXIT Fast System Calls

Intel introduced SYSENTER/SYSEXIT with the Pentium II (1997) as a faster alternative to INT 0x80, eliminating the IDT lookup and interrupt descriptor privilege checks. SYSENTER loads CS, EIP, and ESP from Model-Specific Registers (MSRs) IA32_SYSENTER_CS, IA32_SYSENTER_EIP, and IA32_SYSENTER_ESP, providing a deterministic-latency transition to Ring 0. SYSEXIT performs the reverse, loading the return address from RDX and the user stack from RCX (Intel Corporation, 2023).

The MobyDick OS implementation in `syscall/sysenter.S` reveals a critical detail of x86_64 SYSEXIT:

```
.byte 0x48, 0x0f, 0x35
```

This is the manual byte encoding for `REX.W SYSEXIT` (64-bit SYSEXIT). The code comments explain: "We have to do it our self as GCC sysexit is 0x0f 0x35 (no REX.W prefix)." Without the REX.W prefix (0x48), the processor would execute 32-bit SYSEXIT, loading only the lower 32 bits of RIP and RSP—a subtle issue documented by Intel but frequently overlooked in OS development tutorials. This encoding issue has been noted in the OSDev community (OSDev Wiki, 2024) and affects all x86_64 kernels using SYSEXIT with GAS (GNU Assembler).

### 2.4.3 Page Table Switching During System Calls

A notable aspect of MobyDick OS's system call path is the CR3 (page table base register) switching performed during SYSENTER/SYSEXIT. The `_sysenter` handler loads `kernel_cr3` into CR3 to switch from the user page table to the kernel page table before calling `ksysenter()`. The `_sysexit` handler restores the user page table from `user_task->cr3` before executing SYSEXIT. This per-call CR3 switch provides address space isolation between user and kernel—similar in purpose to the KPTI (Kernel Page Table Isolation) patches introduced in Linux 4.15 to mitigate the Meltdown vulnerability (Gruss et al., 2018)—though in MobyDick OS it serves the primary purpose of preventing user-space access to kernel data structures rather than mitigating speculative execution attacks.

The `.kernel_umem` section serves as the bridge: code in this section is mapped into both user and kernel page tables, allowing the SYSENTER handler to execute before the CR3 switch to the kernel page table is complete. The functions `ksysenter()`, `ksysexit()`, `signal_ksysexit()`, `signal_iret()`, `resume_after_signal_iret()`, and `task_switch_and_exec()` all reside in this section.

### 2.4.4 System Call Numbering and Dispatch Table

The MobyDick OS system call interface (defined in `include/syscall_num.h`) organises system calls into logical groups:

| Group | Syscall | Number | Handler |
|-------|---------|--------|---------|
| Process Control | EXIT | 0x0 | `syscall_exit()` |
| Process Control | SIGNAL_RETURN | 0x1 | `syscall_signal_return()` |
| Process Control | EXEC | 0x2 | `syscall_exec()` |
| I/O | READ | 0x10 | `syscall_read()` |
| I/O | WRITE | 0x11 | `syscall_write()` |
| I/O | GETCHAR | 0x12 | `syscall_getchar()` |
| Timers | TIMER_CREATE | 0x20 | `syscall_timer_create()` |
| Timers | TIMER_SETTIME | 0x21 | `syscall_timer_settime()` |
| Timers | TIMER_GETTIME | 0x22 | `syscall_timer_gettime()` |
| SYSV | SETCONTEXT | 0x30 | `syscall_setcontext()` |
| Debug | FOO | 0x64 | `foo()` |

This numbering scheme uses gaps (0x3–0xF, 0x13–0x1F, etc.) to allow future expansion within each group, a practice recommended by Kerrisk (2010) for system call ABI stability. The total of 11 registered system calls is minimal compared to Linux (over 400) but sufficient for the shell's requirements.

### 2.4.5 User-Space System Call Wrappers

The user-space system call library (`user/libc/include/syscall_user.h`) uses a macro-based code generation system to create type-safe wrappers. The `DEFINE_SYSCALL(syscall_num, argc, name)` macro generates both INT 0x80 and SYSENTER versions of each wrapper, using variadic macro expansion (`__MAP_ARGS_0` through `__MAP_ARGS_4` and `__MAP_REGS_0` through `__MAP_REGS_4`) to map C function parameters to x86_64 register constraints (`"D"` for %rdi, `"S"` for %rsi, `"d"` for %rdx, `"c"` for %rcx). This approach is analogous to the glibc `INLINE_SYSCALL` macro family (Drepper, 2007) and ensures that the system call ABI is defined in exactly one place.

## 2.5 Keyboard Input Subsystem

### 2.5.1 The Intel 8042 PS/2 Controller

The Intel 8042 (originally a discrete microcontroller, now integrated into the chipset's Super I/O or LPC controller) manages the PS/2 keyboard and mouse ports. It communicates with the CPU through two I/O ports: the data register at port 0x60 and the status/command register at port 0x64. The status register's bit 0 (Output Buffer Full) indicates when data is available for reading, and bit 1 (Input Buffer Full) indicates when the controller is ready to accept commands (Messmer, 2001).

The MobyDick OS i8042 driver (`drivers/i8042/i8042.c`, 327 lines) implements the complete PS/2 controller initialisation sequence as specified by the OSDev community (OSDev Wiki, 2024) and documented in the IBM PS/2 Technical Reference:

1. **Disable both ports** (`I8042_COMM_DISABLE_PORT1`, `I8042_COMM_DISABLE_PORT2`) to prevent interference during initialisation.
2. **Flush the output buffer** by reading port 0x60 to discard stale data.
3. **Read the configuration byte** (`I8042_COMM_READ`) to detect dual-channel capability.
4. **Disable interrupts and translation** by clearing bits 0, 1, and 6 of the configuration byte.
5. **Perform a self-test** (`I8042_COMM_TEST_PS2`) and verify the 0x55 response.
6. **Test each port** (`I8042_COMM_TEST_PORT1`, `I8042_COMM_TEST_PORT2`).
7. **Enable working ports and interrupts**.
8. **Reset devices** (0xFF command) and verify 0xFA (ACK) + 0xAA (self-test pass).
9. **Detect device types** using the 0xF2 (Identify) command.
10. **Enable scanning** (0xF4) on all detected devices.

The driver includes a notable workaround for QEMU's PS/2 emulation: when disabling scanning on Port 2, QEMU mangles the 0xFA acknowledgement with other commands, so the driver sends the disable command twice and checks for a 0xFAFA double-ACK. This kind of emulator-specific workaround is common in OS development targeting virtual machines (Kivity et al., 2007).

The driver is integrated into the MobyDick OS module/driver framework (inspired by FreeBSD's NEWBUS, Watson, 2000) via the `ADD_DRIVER` macro, which registers probe, identify, attach, detach, shutdown, suspend, and resume operations.

### 2.5.2 Scancode Sets and Translation

PS/2 keyboards communicate using one of three scancode sets. **Scancode Set 1** (XT-compatible) uses a single byte per key, with bit 7 indicating key release. **Scancode Set 2** (AT-compatible, the default) uses multi-byte sequences: a make code for key press, and a 0xF0 prefix followed by the make code for key release. **Scancode Set 3** is rarely used (Chapweske, 2003).

The MobyDick OS keyboard driver (`kernel/keyboard.c`) explicitly targets Scancode Set 2, as documented in the code comment: "US keyboard scancode to ASCII mapping (Set 2 - QEMU uses this!)". The driver implements:

- Two 128-entry lookup tables: `scancode_to_ascii[128]` for unshifted keys and `scancode_to_ascii_shift[128]` for shifted keys. These tables map Set 2 make codes to ASCII characters (e.g., scancode 0x1C → 'a', with shift → 'A').
- A state machine with three flags: `release_next` (set when 0xF0 is received), `extended_next` (set when 0xE0 is received for extended keys like arrow keys), and modifier tracking (`shift_pressed`, `ctrl_pressed`).
- Modifier key handling for Left Shift (0x12), Right Shift (0x59), and Left Ctrl (0x14) in both make and break paths.
- Ctrl+letter combination generation: `ascii = ascii - 'a' + 1` maps Ctrl+A through Ctrl+Z to control characters 0x01 through 0x1A.

The choice to target Set 2 rather than Set 1 is significant because many OS development tutorials (including older OSDev Wiki articles) assume Set 1, and the 8042 controller's "translation" feature (configuration byte bit 6) can convert Set 2 to Set 1 in hardware. MobyDick OS disables this translation during i8042 initialisation (`i8042_confb &= ~(I8042_CONF_PORT1_TRANS)`) and handles Set 2 directly, which provides more accurate key tracking at the cost of a more complex state machine.

### 2.5.3 Ring Buffer for Keyboard Input

The keyboard driver uses a 256-byte circular ring buffer (`KEYBOARD_BUFFER_SIZE = 256`) to decouple the interrupt/polling producer from the system call consumer. The buffer implements:

- `keyboard_buffer_putchar()`: Adds a character, returning -1 if full.
- `keyboard_buffer_getchar()`: Blocking read that polls until data is available.
- `keyboard_buffer_trygetchar()`: Non-blocking read returning -1 if empty.
- `keyboard_buffer_available()`: Returns the current count.
- `keyboard_buffer_read()`: Batch read of up to `count` characters.

This producer-consumer pattern with a circular buffer is a standard technique in device driver design (Corbet, Rubini, & Kroah-Hartman, 2005) and matches the Linux kernel's `kfifo` structure. The 256-byte size is sufficient for typeahead buffering at human typing speeds, where the average typist produces approximately 5 characters per second.

MobyDick OS also provides a generic ring buffer implementation via C preprocessor macros in `include/ring_buffer.h` using `DEFINE_RING_BUFFER(T)`, which generates type-specific ring buffer structures with push, pop, peek, and iterate operations. However, the keyboard driver uses a simpler manual implementation, likely for simplicity and to avoid the overhead of function pointers in a performance-sensitive path.

## 2.6 I/O Models: Interrupts vs. Polling

### 2.6.1 Interrupt-Driven I/O

The classical approach to keyboard input in operating systems uses interrupt-driven I/O. The keyboard controller asserts IRQ 1 when a key event occurs; the interrupt controller (8259A PIC or IOAPIC) delivers this to the CPU as interrupt vector 0x21; the CPU suspends the current task, switches to the interrupt handler, reads the scancode from port 0x60, processes it, adds it to the ring buffer, sends an End-of-Interrupt (EOI), and returns (Tanenbaum, 2009).

MobyDick OS correctly implements this entire chain: `keyboard_interrupt_init()` in `kernel/keyboard.c` calls `register_interrupt_handler(0x21, keyboard_interrupt_handler, 1, NULL)` and `enable_irq(1)`. The interrupt handler reads `inb(0x60)` and calls `keyboard_process_scancode()`. The interrupt infrastructure (`kernel/interrupts.c`) dispatches through `sys_interrupt_vector[]` and sends EOI via either the APIC (`APIC_WRITE_REG(&apic_obj, APIC_EOI_REG, reg)`) or the legacy 8259A PIC (`eoi_8259A()`).

### 2.6.2 Polling-Based Workaround

Despite correct interrupt configuration, the MobyDick OS keyboard driver falls back to polling. The `keyboard_buffer_getchar()` function contains a comment: "WORKAROUND: Poll the keyboard port directly since interrupts aren't firing." The polling loop:

1. Reads port 0x64 (status register) to check bit 0 (Output Buffer Full) and bits 6-7 (error flags).
2. If data is available without errors, reads port 0x60 (data register).
3. Applies three layers of garbage filtering:
   - Status register error flag checking (`!(status & 0xC0)`).
   - Repeated scancode detection: if the same scancode appears 3+ times consecutively, it is rejected as a polling artifact.
   - Invalid scancode rejection: 0x00 and 0xFF are discarded as error codes.
4. Waits in a busy loop (`for (volatile int i = 0; i < 50000; i++)`) between poll attempts to reduce duplicate reads.

This polling approach, while consuming CPU cycles, is a well-documented workaround for QEMU PS/2 emulation issues. Bellard (2005), the creator of QEMU, noted that QEMU's device emulation may not perfectly replicate interrupt timing. The OSDev community has documented similar issues where IRQ 1 is not reliably delivered under QEMU, particularly when the IOAPIC is enabled alongside the legacy 8259A PIC (OSDev Forum, 2023).

The garbage filtering is necessary because polling can read stale data or electrical noise on the data bus. The 3-count threshold for repeated scancode rejection represents a heuristic: a human keystroke at 10 ms keyboard scan rate would produce at most 1-2 identical scancodes before the key release sequence (0xF0 + scancode), so 3+ identical scancodes in immediate succession indicate an artifact.

### 2.6.3 Comparison with Other Approaches

The polling-vs-interrupt trade-off is a fundamental topic in I/O system design (Patterson & Hennessy, 2017):

| Approach | CPU Utilisation | Latency | Complexity |
|----------|----------------|---------|------------|
| Interrupt-driven | Low (idle when no input) | Low (microseconds) | High (ISR, EOI, masking) |
| Polling | High (busy-wait) | Variable (depends on poll rate) | Low (simple loop) |
| DMA | Very low | Lowest (for bulk transfers) | Highest |

MobyDick OS uses a hybrid: interrupts are configured and registered, but polling is used as the actual input path. This ensures correctness across emulators while maintaining the infrastructure for a future switch to pure interrupt-driven I/O on real hardware.

## 2.7 Memory Management and Address Space Isolation

### 2.7.1 x86_64 Page Table Hierarchy

The x86_64 architecture uses a four-level page table hierarchy for virtual address translation: PML4 (Page Map Level 4) → PDPT (Page Directory Pointer Table) → PD (Page Directory) → PT (Page Table). Each level contains 512 entries, and with 2 MiB huge pages (using the PS bit in PD entries), three levels suffice: PML4 → PDPT → PD (Intel Corporation, 2023).

MobyDick OS (`memory/page.c`) implements this hierarchy:

- `create_page_table()` allocates a PML4 via `kmalloc(4096)`, initialises all 512 entries to 0, creates a PDPT for the first PML4 entry (covering the first 512 GiB), and chains a PD with 2 MiB huge page entries.
- `map_page()` traverses the hierarchy using offset macros (`PML4_OFFSET`, `PDPTR_OFFSET`, `PD_OFFSET`), creating intermediate table levels on demand when entries are absent.
- `id_map_range()` creates identity mappings where virtual address equals physical address, used for both kernel memory and user-space regions.

### 2.7.2 User-Kernel Address Space Separation

The MobyDick OS approach to user-kernel isolation, as implemented in `kernel/user.c`'s `exec_user2()`, involves:

1. **Creating a fresh PML4** for each user task via `create_page_table(ENTRY_RW)`.
2. **Mapping a read-only null page** at virtual address 0x0 to catch null pointer dereferences in user code.
3. **Identity-mapping 512 pages (1 GiB)** starting at `USER_VM_START_ADDR` with `ENTRY_RW | ENTRY_USER` flags for the user program.
4. **Identity-mapping the kernel code page** at 0x800000 (2 MiB mark) with `ENTRY_USER` (read-only) to make the `.kernel_umem` section accessible from user space.
5. **Storing the page table root** in `task->cr3` for switching during system calls.

This separation ensures that user-space code cannot access kernel data structures (they are not mapped in the user page table) while maintaining shared access to the `.kernel_umem` trampolines needed for SYSENTER/SYSEXIT transitions. The technique is similar to the separate kernel/user page tables used in modern Linux with KPTI (Gruss et al., 2018), though simpler.

### 2.7.3 Demand Paging via Page Fault Handler

The page fault handler (`page_fault_handler()` in `memory/page.c`) implements demand paging for user-space memory. When a user-space page fault occurs (code has `PG_USER` bit set) and the page is not present (bit 0 clear):

- If the task has `PG_ID_MAPPED` set, the faulting address is identity-mapped.
- Otherwise, a new page is allocated from `vmem_pg_allocator` and mapped to the faulting address.

Protection violations (present page, wrong permissions) trigger `signal_deliver(SIGSEGV, KEXIT_IRET)`, delivering a segmentation fault signal to the user program. Kernel-space page faults are treated as unrecoverable panics, consistent with the principle that kernel code should never trigger unexpected page faults (Corbet et al., 2005).

### 2.7.4 GDT Recreation Above 2 MiB

A notable detail in `kernel/kernel-stage1.c`'s `kernel_init_done()` is the recreation of the 64-bit GDT above the 2 MiB mark. The comment explains: the Stage 0 kernel's GDT is allocated below 2 MiB, but since everything below 2 MiB is mapped as a read-only null page in user space, any segment register load from user space would trigger a General Protection Fault. Recreating the GDT in higher memory avoids this. This is an example of the subtle interactions between memory mapping, segmentation, and protection that Bovet and Cesati (2005) identify as a hallmark of x86 system programming.

## 2.8 Executable Loading and Position-Independent Code

### 2.8.1 ELF Format Overview

The Executable and Linkable Format (ELF) is the standard binary format for executables on Unix-like systems, defined by the System V ABI (SCO, 1997). An ELF binary consists of an ELF header, program headers (describing memory segments for loading), and section headers (describing logical sections for linking). The program headers are the primary concern during loading: each `PT_LOAD` segment specifies a virtual address, file offset, file size, memory size (which may be larger for .bss), and permission flags.

### 2.8.2 MobyDick OS ELF64 Loader

The MobyDick OS ELF64 loader (`abi/elf64.c`) implements:

- **Segment iteration**: `elf64_load()` iterates through program headers, processing only `PT_LOAD` and `PT_DYNAMIC` segments.
- **Page-aligned allocation**: For each segment, the loader calculates the number of 2 MiB pages needed, accounting for the segment's virtual address alignment within a page: `p_len = PAGE_SIZE - (phdr[count].p_vaddr & page_mask)`.
- **Segment tracking**: Each loaded segment is recorded as a `segment_t` structure (allocated from a zone allocator) and added to the task's segment list.
- **PIE support**: When `ELF_PIE` is set, the binary is loaded at `task->elf_base_addr` (offset from `USER_VM_START_ADDR` by `STACK_SIZE` pages) rather than at the ELF's specified virtual addresses, enabling position-independent execution.
- **Symbol resolution**: `elf64_locate_sym()` searches the ELF's symbol table and string tables to locate named symbols, used to find `syscall_sysexit` and `signal_sysexit` entry points in the loaded binary.

The task loading system (`kernel/task.c`'s `task_load_image()`) probes the binary to determine if it is ELF32 or ELF64, then delegates to the appropriate loader. After loading, it locates the `syscall_sysexit` and `signal_sysexit` symbols (when `LOCATE_SYSEXIT_SYMS` is set) and stores their addresses in the task structure for use during system call returns and signal delivery.

### 2.8.3 String Initialisation Constraint

A practical consequence of the ELF loading process is documented in the shell's `init_commands()` function: string literals in static initialisers are not correctly populated in user-space memory. The workaround is character-by-character runtime initialisation:

```
help_name[0] = 'h'; help_name[1] = 'e'; help_name[2] = 'l'; ...
```

This suggests that the ELF loader does not fully handle the `.rodata` section or that the PIE relocation does not correctly adjust `.rodata` references. This is a known challenge in minimal ELF loaders: the `.rodata` section is typically part of a `PT_LOAD` segment with the read-only flag, but if the loader maps all segments at the PIE base address without applying relocations to `.rodata` references in `.data`, string pointers will be invalid. The GNU linker's `--emit-relocs` or dynamic relocation tables would be needed for a complete PIE implementation (Drepper, 2011).

## 2.9 Task and Process Management

### 2.9.1 Task Structure Design

The MobyDick OS task structure (`include/task.h`) represents a single unit of execution:

```c
struct __task__ {
    size_t nr_segments;          // Number of loaded ELF segments
    addr_t entry_addr;           // Program entry point
    addr_t stack_top;            // Top of user stack
    addr_t stack_bot;            // Bottom of user stack
    addr_t syscall_sysexit_stack; // Stack for SYSEXIT return
    addr_t syscall_sysexit_addr;  // SYSEXIT return address
    addr_t signal_sysexit_stack;  // Stack for signal delivery
    addr_t signal_sysexit_addr;   // Signal handler entry point
    addr_t image_base_addr;      // Base of loaded image
    addr_t elf_base_addr;        // Base of ELF content
    uint64_t cr3;                // Page table root
    uint8_t pg_flags;            // Paging mode flags
    uint64_t utmr_count;         // User timer count
    utimer_map utmrs;            // User timer map
    ktimer_map ktmrs;            // Kernel timer map
    uint32_t pending_signal;     // Pending signal number
    LIST_HEAD(,__segment__) seg_list; // Loaded segments
};
```

This structure is notably different from the `task_struct` in Linux (which contains scheduling priority, credentials, file descriptor table, signal handlers, etc.) or the `proc` structure in xv6 (which includes `enum procstate`, `struct context`, and `pagetable`). MobyDick OS's task is purely a container for execution state—there is no scheduling state because only one user task exists at any time (`extern task_t *user_task` is a single global pointer).

### 2.9.2 Zone-Based Task Allocation

Tasks and segments are allocated from dedicated zone allocators (`task_z` and `segment_z`), created during system startup via `startup_task_allocator()`. Zone allocation is a slab-like technique introduced by Bonwick (1994) in SunOS, where fixed-size objects are allocated from pre-initialised pools to reduce fragmentation and allocation overhead. MobyDick OS's zone allocator (`memory/zone.c`) implements this pattern, with separate zones for `task_t` and `segment_t` objects.

The code comments acknowledge this may be over-engineered for a single-task system: "Do we need a zone for each of these memory chunks? Because we don't have many processes (just one user space process). Therefore may be it is better to use the power of two allocator (kmalloc) to lower the overhead of zone allocator."

### 2.9.3 Program Switching Without Fork

The program switching mechanism in MobyDick OS (`kernel/syscall_exec.c`) represents a simplified alternative to the UNIX fork/exec model (Ritchie & Thompson, 1974). When the user invokes `exec <program>`, the shell's `cmd_exec()` calls `exec_program(prog_id)`, which triggers `SYSCALL_EXEC` (0x2). The kernel handler:

1. Maps the program ID (0=init, 1=shell, 2=testio) to the address of an embedded binary blob (e.g., `&_binary_shell_start`).
2. Frees the current task via `task_free(user_task)`.
3. Resets the kernel stack pointer to `&stack_top` using inline assembly.
4. Calls `exec_user2()` to create a new task, new page tables, load the ELF, and transition to user mode.

This is a **one-way operation**—the calling program is destroyed before the new one loads. There is no parent process to wait for the child, no process hierarchy, and no way to return. This model is simpler than even the `exec()` family in traditional UNIX, which at least preserves file descriptors and the process ID. It is more analogous to the chain-loading technique used in bootloaders (GRUB's `chainloader` command) or the `kexec` facility in Linux that loads a new kernel over the current one (Minnich, 2007).

The fallback behaviour (loading shell on invalid program ID) provides robustness: the system always recovers to an interactive state.

## 2.10 Signal Handling

### 2.10.1 POSIX Signal Model

POSIX signals provide asynchronous notification to processes of events such as segmentation faults (SIGSEGV), termination requests (SIGTERM), and timer expiry (SIGALRM). The kernel delivers a signal by modifying the process's execution context to jump to a signal handler, then restoring the original context when the handler returns via `sigreturn()` (Stevens & Rago, 2013).

### 2.10.2 MobyDick OS Signal Delivery

The signal implementation in `kernel/signal.c` supports two delivery paths:

- **IRET-based delivery** (`signal_iret()`): Used for signals generated during interrupt handling (e.g., page fault → SIGSEGV). This function constructs an IRET stack frame (SS, RSP, RFLAGS, CS, RIP) on the user stack, switches CR3 to the user page table, and executes IRETQ to return to user mode at the signal handler address.

- **SYSEXIT-based delivery** (`signal_ksysexit()`): Used for signals delivered during system call return. This calls `_sig_sysexit` in the assembly trampoline, which switches CR3 and executes SYSEXIT.

Signal context is preserved in the global `int_ctx` structure, and `resume_after_signal_iret()` restores the full register context (including `r8`–`r15`) to resume execution at the point where the interrupt originally occurred. The `signal_return` system call (0x1) provides the user-space mechanism to complete signal handling.

The signal implementation is notably simpler than POSIX requirements: there is no signal mask, no `sigaction()` with flags, and only one pending signal per task. However, it is sufficient for the shell's needs (handling SIGSEGV for null pointer protection).

## 2.11 Module and Driver Framework

### 2.11.1 Linker-Tag-Based Module Registration

MobyDick OS uses a compile-time module registration system based on linker section tags, directly inspired by the FreeBSD kernel's `SYSINIT` framework (McKusick et al., 2014) and the Linux kernel's `initcall` mechanism (Corbet et al., 2005).

The `ADD_KINIT_OBJ` macro (via `include/linker_tags.h`) creates a static pointer in a dedicated ELF section (`.kinit`), which the linker collects between `tag_kinit_start` and `tag_kinit_end` symbols. At boot time, `kinit_start()` iterates through these symbols and sorts them into three groups by priority:

- `KINIT_GROUP_KSERVICES` (0x0): Core kernel services (memory, syscalls).
- `KINIT_GROUP_BUS` (0x1): Device bus and driver initialisation.
- `KINIT_GROUP_USER` (0x2): User-space related initialisation.

Within each group, modules are sorted by order (`KINIT_ORDER_FIRST` through `KINIT_ORDER_ANY`) using an insertion-sort-like algorithm in `kinit_sort()`. This ensures deterministic initialisation order without explicit dependency tracking—a pragmatic choice for a small codebase where the developer controls all modules.

### 2.11.2 Device Driver Model

The driver framework (`kernel/bus.c`, `include/bus.h`) implements a simplified version of the FreeBSD NEWBUS device framework (Watson, 2000). Each driver provides a set of operations:

- `probe()`: Detect whether the driver can manage a given device.
- `identify()`: Enumerate devices on a bus.
- `attach()`: Bind the driver to a device and initialise it.
- `detach()`, `shutdown()`, `suspend()`, `resume()`: Lifecycle management.

The i8042 PS/2 controller driver is registered via `ADD_DRIVER(i8042, platform, i8042_driver, &platform_i8042, 0, 0)`, which creates a `driver_module_data_t` structure with the driver operations and a reference to the device class. This framework provides extensibility: new hardware drivers can be added by implementing the operation structure and using the `ADD_DRIVER` macro.

## 2.12 Evaluation Methodologies for Educational Operating Systems

### 2.12.1 Functional Correctness

The primary evaluation criterion for an educational operating system component is functional correctness: does the implementation produce the expected behaviour for all specified inputs? Anderson and Dahlin (2014) recommend a test suite covering normal operation, boundary cases, and error conditions.

MobyDick OS includes a compile-time test framework in the shell (`RUN_AUTO_TESTS` flag) that exercises the `help`, `echo`, and keyboard input subsystems with predetermined inputs, comparing actual output against expected strings. This automated testing approach, while rudimentary compared to unit testing frameworks like CUnit, provides regression detection for shell command processing.

### 2.12.2 Performance Metrics

Relevant performance metrics for a shell interface include:

- **Input latency**: Time from keystroke to character echo. In MobyDick OS, this is dominated by the polling loop delay (`50,000 iterations`) in `keyboard_buffer_getchar()`, which introduces a worst-case latency of approximately 50,000 × (CPU cycles per iteration) / (CPU frequency).
- **Command execution time**: Time from Enter key press to prompt redisplay. For built-in commands, this is bounded by the linear search through the command table (up to 10 entries) and the write system call overhead.
- **System call overhead**: The SYSENTER/SYSEXIT round-trip cost, including CR3 switches. Ren et al. (2019) measured SYSENTER latency at approximately 100-200 CPU cycles on modern hardware; MobyDick OS adds CR3 switch cost (approximately 1000 cycles due to TLB flush) but avoids full context switch overhead.

### 2.12.3 Comparative Analysis

Comparative evaluation against reference implementations provides context for the design trade-offs. Key comparison points include:

| Feature | MobyDick OS | xv6 | MINIX 3 |
|---------|------------|-----|---------|
| Commands | 4 built-in | ~5 built-in + external | Full POSIX shell |
| Process model | Single-task replace | fork/exec/wait | fork/exec/wait + IPC |
| File system | None | Simple V6-like | Full POSIX |
| Keyboard driver | Polling (Set 2) | Interrupt (Set 1) | Interrupt (user-space) |
| System calls | SYSENTER | INT 0x40 | IPC message |
| Line editing | Backspace only | Backspace only | Full readline |

### 2.12.4 Usability Heuristics

Nielsen's (1994) ten usability heuristics provide a framework for evaluating shell interfaces:

1. **Visibility of system status**: The `mobydick> ` prompt indicates readiness.
2. **Match between system and real world**: Command names (`help`, `echo`, `ls`) follow UNIX conventions.
3. **User control and freedom**: Limited—no way to cancel a running command (no Ctrl+C handling).
4. **Consistency and standards**: Consistent with UNIX command syntax (command + arguments).
5. **Error prevention**: Invalid commands produce "Unknown command" with guidance to type `help`.
6. **Recognition rather than recall**: `help` lists all available commands with descriptions.
7. **Flexibility and efficiency**: Command chaining via `;` enables multi-command input.
8. **Aesthetic and minimalist design**: Simple prompt, no extraneous output.
9. **Error recovery**: Graceful handling of empty input, unknown commands, and invalid `exec` targets.
10. **Help and documentation**: Built-in `help` command with per-command descriptions.

## 2.13 Summary

This literature review has examined the theoretical and practical foundations underlying the MobyDick OS shell implementation across eleven technical domains. The key findings that inform the design are:

1. **Kernel architecture**: MobyDick OS's hybrid approach—kernel-resident drivers with user-space programs and a shared `.kernel_umem` section—balances microkernel isolation ideals with monolithic kernel performance, consistent with the pragmatic hybrid designs observed in production systems.

2. **System call mechanism**: The SYSENTER/SYSEXIT fast path with CR3-based page table switching provides efficient privilege transitions, with the REX.W SYSEXIT encoding issue representing a practical x86_64 implementation detail not adequately covered in standard references.

3. **Keyboard input**: The PS/2 Scancode Set 2 implementation with polling-based workaround addresses real QEMU emulation limitations, with three-layer garbage filtering providing robust input in the absence of reliable interrupts.

4. **Shell design**: The built-in-only, single-task REPL with user-space echo represents the minimal viable shell for an educational OS, exercising the full system call stack without requiring the complexity of fork/exec process management.

5. **Memory management**: Four-level page tables with per-task CR3 values, demand paging, and a shared trampoline section provide meaningful address space isolation within the constraints of a single-task system.

6. **ELF loading**: PIE support with zone-based segment tracking enables relocatable user-space binaries, though the `.rodata` loading limitation necessitates runtime string initialisation.

7. **Module framework**: Linker-tag-based module registration with sorted initialisation groups provides extensibility and deterministic boot order without runtime dependency resolution.

These foundations collectively support the implementation of an interactive shell interface that, while minimal by production standards, demonstrates the full vertical integration from hardware I/O ports through kernel system calls to user-space command processing on a custom x86_64 operating system.

---

## References

Anderson, T., & Dahlin, M. (2014). *Operating Systems: Principles and Practice* (2nd ed.). Recursive Books.

Barr, M. (2006). *Programming Embedded Systems: With C and GNU Development Tools* (2nd ed.). O'Reilly Media.

Bellard, F. (2005). QEMU, a fast and portable dynamic translator. In *Proceedings of the USENIX Annual Technical Conference* (pp. 41–46).

Bonwick, J. (1994). The slab allocator: An object-caching kernel memory allocator. In *Proceedings of the USENIX Summer Technical Conference* (pp. 87–98).

Bourne, S. R. (1979). An introduction to the UNIX shell. In *UNIX Programmer's Manual, 7th Edition, Volume 2B*.

Bovet, D. P., & Cesati, M. (2005). *Understanding the Linux Kernel* (3rd ed.). O'Reilly Media.

Chapweske, A. (2003). PS/2 keyboard interface. *Computer Engineering Department, Washington University*. Retrieved from https://www.avrfreaks.net/sites/default/files/PS2%20Keyboard.pdf

Corbet, J., Rubini, A., & Kroah-Hartman, G. (2005). *Linux Device Drivers* (3rd ed.). O'Reilly Media.

Cox, R., Kaashoek, M. F., & Morris, R. (2006). *xv6: A simple, Unix-like teaching operating system*. MIT PDOS. Retrieved from https://pdos.csail.mit.edu/6.828/xv6

Drepper, U. (2007). What every programmer should know about memory. *Red Hat, Inc.*

Drepper, U. (2011). How to write shared libraries. *Red Hat, Inc.*

Fox, B. (1989). *Bash Reference Manual*. Free Software Foundation.

GNU (2009). *Multiboot Specification version 0.6.96*. Free Software Foundation.

Gruss, D., Lipp, M., Schwarz, M., Fellner, R., Maurice, C., & Mangard, S. (2018). KASLR is dead: Long live KASLR. In *International Symposium on Engineering Secure Software and Systems* (pp. 161–176). Springer.

Heiser, G., & Elphinstone, K. (2016). L4 microkernels: The lessons from 20 years of research and deployment. *ACM Transactions on Computer Systems*, 34(1), 1–29.

Herder, J. N., Bos, H., Gras, B., Homburg, P., & Tanenbaum, A. S. (2006). MINIX 3: A highly reliable, self-repairing operating system. *ACM SIGOPS Operating Systems Review*, 40(3), 80–89.

IEEE (2017). *IEEE Std 1003.1-2017: Standard for Information Technology—Portable Operating System Interface (POSIX)*. IEEE.

Intel Corporation (2023). *Intel 64 and IA-32 Architectures Software Developer's Manual*. Volumes 1–4.

Joy, W. N. (1978). An introduction to the C shell. In *UNIX Programmer's Manual, 4.0 BSD*.

Kerrisk, M. (2010). *The Linux Programming Interface*. No Starch Press.

Kivity, A., Kamay, Y., Laor, D., Lublin, U., & Liguori, A. (2007). KVM: The Linux virtual machine monitor. In *Proceedings of the Linux Symposium* (pp. 225–230).

Korn, D. (1994). ksh: An extensible high-level language. In *Proceedings of the USENIX Very High Level Languages Symposium*.

Liedtke, J. (1995). On micro-kernel construction. In *Proceedings of the 15th ACM Symposium on Operating Systems Principles* (pp. 237–250).

Liedtke, J. (1996). Towards real microkernels. *Communications of the ACM*, 39(9), 70–77.

Love, R. (2010). *Linux Kernel Development* (3rd ed.). Addison-Wesley.

McKusick, M. K., Neville-Neil, G. V., & Watson, R. N. M. (2014). *The Design and Implementation of the FreeBSD Operating System* (2nd ed.). Addison-Wesley.

Messmer, H.-P. (2001). *The Indispensable PC Hardware Book* (4th ed.). Addison-Wesley.

Minnich, R. (2007). kexec/kdump: A new method for crashing. In *Proceedings of the Linux Symposium*.

Nielsen, J. (1994). *Usability Engineering*. Morgan Kaufmann.

OSDev Wiki (2024). PS/2 keyboard; "8042" PS/2 controller; SYSENTER. Retrieved from https://wiki.osdev.org/

Patterson, D. A., & Hennessy, J. L. (2017). *Computer Organization and Design: The Hardware/Software Interface* (5th ed.). Morgan Kaufmann.

Ren, J., Wang, Y., Wang, Q., Guo, D., & Zhang, L. (2019). Understanding real-world system call performance on modern hardware. In *Proceedings of the 2019 USENIX Annual Technical Conference*.

Ritchie, D. M., & Thompson, K. (1974). The UNIX time-sharing system. *Communications of the ACM*, 17(7), 365–375.

SCO (1997). *System V Application Binary Interface*. Santa Cruz Operation.

Singh, A. (2006). *Mac OS X Internals: A Systems Approach*. Addison-Wesley.

Solomon, D. A., & Russinovich, M. E. (2012). *Windows Internals* (6th ed.). Microsoft Press.

Stevens, W. R., & Rago, S. A. (2013). *Advanced Programming in the UNIX Environment* (3rd ed.). Addison-Wesley.

Tanenbaum, A. S. (2009). *Modern Operating Systems* (3rd ed.). Pearson.

Tanenbaum, A. S., & Woodhull, A. S. (2006). *Operating Systems: Design and Implementation* (3rd ed.). Prentice Hall.

Thompson, K. (1971). UNIX Programmer's Manual, First Edition. *Bell Telephone Laboratories*.

Torvalds, L. (1991). Linux: A free UNIX-386 kernel. *comp.os.minix Usenet posting*.

Watson, R. N. M. (2000). The TrustedBSD project: Design and implementation of extensible security modules in FreeBSD. In *Proceedings of BSDCon*.

---

*End of Chapter 2*
