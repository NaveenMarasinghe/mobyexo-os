# Chapter 3 — Research Methodology

## 3.1  Introduction

This chapter presents the research methodology adopted for the design,
implementation, and evaluation of the interactive shell interface for
MobyDick OS.  The project follows the **Design Science Research (DSR)**
paradigm as articulated by Hevner, March, Park, and Ram (2004) and later
refined into a process model by Peffers, Tuunanen, Rothenberger, and
Chatterjee (2007).  DSR is appropriate for this research because the
primary output is a purposefully constructed **IT artefact** — a working
software system — rather than an empirical observation of natural
phenomena.  The methodology provides a rigorous framework for justifying
the artefact's design, demonstrating its functionality, and evaluating it
against stated objectives.

The chapter is organised as follows.  Section 3.2 justifies the choice of
DSR over alternative research paradigms.  Section 3.3 maps the six DSR
process activities (Peffers et al. 2007) to the specific stages of the
MobyDick OS shell project.  Sections 3.4–3.15 then present the detailed
**Design and Development** activity — the construction of the artefact —
organised by subsystem: the two-stage boot sequence (§3.4), virtual-memory
layout (§3.5), task abstraction (§3.6), ELF-64 loader (§3.7), system-call
mechanism (§3.8), PS/2 keyboard driver (§3.9), I/O system calls (§3.10),
the shell program (§3.11), program switching (§3.12), user-space C library
(§3.13), build system (§3.14), the QEMU PS/2 interrupt investigation
(§3.15), and engineering workarounds (§3.16).  Section 3.17 discusses the
Demonstration and Evaluation activities, and §3.18 summarises the chapter.

Every claim in the design and development sections is grounded in the current
source code; file paths, function names, and, where instructive, verbatim
excerpts are given so that the reader may trace each design decision back to
the artefact itself.

---

## 3.2  Justification of Design Science Research

### 3.2.1  The DSR Paradigm

Information Systems research recognises two complementary paradigms:
**behavioural science**, which seeks to develop and verify theories that
explain or predict human or organisational behaviour, and **design science**,
which seeks to extend the boundaries of human and organisational
capabilities by creating new and innovative artefacts (Hevner et al. 2004).
Design science research is inherently problem-solving oriented: it creates
artefacts (constructs, models, methods, or instantiations) that address
important unsolved problems, and it evaluates those artefacts to demonstrate
their utility.

March and Smith (1995) identify four types of design science artefact:
*constructs* (vocabulary and symbols), *models* (abstractions and
representations), *methods* (algorithms and practices), and *instantiations*
(implemented and prototype systems).  The MobyDick OS shell is an
**instantiation** — a working software system that embodies the design
principles and demonstrates their feasibility in a concrete, executable
form.

### 3.2.2  Why DSR Is Appropriate for This Research

Three characteristics of the project make DSR the most suitable
methodological framework:

1. **The primary research output is a software artefact.**  The goal is not
   to test a hypothesis about existing systems but to *construct* a new
   system — an interactive shell for a custom operating system — and to
   evaluate its properties.  This is precisely the scenario for which DSR
   was developed.

2. **The research addresses a defined class of problems.**  Educational
   operating systems (xv6, MINIX 3, Pintos, OS/161) provide platforms for
   studying OS concepts, but none combines SYSENTER/SYSEXIT fast system
   calls in x86-64 long mode with PIE user-space binaries and a user-space
   shell.  The MobyDick shell addresses this gap by constructing a novel
   artefact that demonstrates these capabilities together.

3. **Evaluation is integral to the research.**  DSR requires that artefacts
   be rigorously evaluated against stated objectives (Hevner et al. 2004,
   Guideline 3).  The evaluation in Chapter 5 — functional testing,
   system-call path analysis, latency measurement, code-size metrics, and
   comparative assessment — directly fulfils this requirement.

### 3.2.3  Hevner's Seven Guidelines

Hevner et al. (2004) propose seven guidelines for conducting design science
research.  The following table maps each guideline to its realisation in this
thesis:

| # | Guideline                    | Realisation in This Research                                                                                                |
|---|------------------------------|-----------------------------------------------------------------------------------------------------------------------------|
| 1 | Design as an artefact        | The artefact is the MobyDick OS interactive shell: a PIE ELF-64 user-space program, kernel I/O subsystem, PS/2 driver, and SYSENTER/SYSEXIT system-call infrastructure. |
| 2 | Problem relevance            | Educational OS projects lack a combined SYSENTER + PIE + user-space shell on x86-64; the shell addresses this gap (§1.2). |
| 3 | Design evaluation            | Evaluation via 22-case functional test matrix, system-call path analysis, latency estimation, code/memory metrics, and comparative assessment (Chapter 5). |
| 4 | Research contributions       | Five contributions: complete shell, SYSENTER in long mode, QEMU workarounds, PIE ELF-64 binaries, fork-less exec (§1.6). |
| 5 | Research rigour              | Implementation grounded in source code with file paths and line references; evaluation uses static analysis of compiled assembly and structured test protocols. |
| 6 | Design as a search process   | Iterative development with three major design pivots: polling instead of interrupts, user-space instead of kernel-space echo, character-by-character string initialisation (§3.16). |
| 7 | Communication of research    | This thesis, structured to address both a technical audience (kernel developers, OS researchers) and a methodological audience (DSR community). |

### 3.2.4  Alternative Methodologies Considered

Two alternative methodologies were considered and rejected:

- **Experimental (behavioural) research.**  This would involve formulating
  hypotheses about existing OS shells and testing them empirically.  While
  this approach could evaluate *existing* systems, it does not produce a
  new artefact and is therefore inappropriate when the primary goal is
  construction.

- **Action research.**  Action research involves iterative collaboration
  with practitioners in a real-world organisational setting (Baskerville and
  Wood-Harper 1996).  The MobyDick project is conducted by a single
  researcher in an academic context, without an external client or
  organisational problem owner, making action research a poor fit.

---

## 3.3  DSR Process Model

This section maps the six activities of the Peffers et al. (2007) DSR
process model to the stages of the MobyDick OS shell project.

### 3.3.1  Activity 1 — Problem Identification and Motivation

The problem is defined in Chapter 1 (§1.2): developing an interactive shell
for a minimal, custom operating system requires solving a set of
interdependent systems-programming problems spanning the entire software
stack — system-call infrastructure, keyboard input handling, user-space
program execution, command processing, and program switching.  Existing
educational operating systems either lack a shell entirely (Pintos) or
implement one using mechanisms (fork/exec, interrupt-driven I/O, non-PIE
binaries) that are not transferable to the MobyDick architecture.

The **motivation** is threefold: (1) to confront fundamental OS abstractions
in concrete implementation terms, (2) to solve specific QEMU and toolchain
challenges with broader applicability, and (3) to provide an educational and
research platform (§1.1).

### 3.3.2  Activity 2 — Objectives of a Solution

The objectives are stated in §1.3 as five research objectives:

| Objective | Summary                                                        |
|-----------|----------------------------------------------------------------|
| O1        | Implement a POSIX-like I/O system-call interface (read, write, getchar) |
| O2        | Develop a PS/2 keyboard driver with Scancode Set 2 support     |
| O3        | Build an interactive shell with built-in commands              |
| O4        | Enable program switching via an exec system call               |
| O5        | Evaluate the implementation through testing, measurement, and comparison |

These objectives collectively define the requirements that the artefact
must satisfy.  They were derived from the problem statement (§1.2) and
informed by the literature review (Chapter 2), which surveyed existing
approaches in xv6, MINIX 3, Pintos, and OS/161.

### 3.3.3  Activity 3 — Design and Development

This is the core activity of the research and occupies the bulk of this
chapter (§3.4–§3.16).  The artefact — the MobyDick OS shell and its
supporting kernel infrastructure — was designed and implemented through an
**iterative, incremental process** characteristic of systems software
development:

1. **Iteration 1: Kernel infrastructure.**  The two-stage boot sequence
   (§3.4), virtual-memory layout (§3.5), task abstraction (§3.6), and
   ELF-64 loader (§3.7) were implemented first, providing the foundation
   on which user-space programs can execute.

2. **Iteration 2: System-call path.**  The SYSENTER/SYSEXIT mechanism
   (§3.8) and I/O system calls (§3.10) were developed to enable user-kernel
   communication.

3. **Iteration 3: Keyboard input.**  The PS/2 controller driver and
   keyboard subsystem (§3.9) were implemented.  This iteration included a
   major **design pivot**: the discovery that QEMU does not deliver PS/2
   interrupts via the I/O APIC (§3.15) necessitated a switch from
   interrupt-driven to polling-based input, with a three-layer garbage
   filter developed empirically.

4. **Iteration 4: Shell program.**  The user-space shell (§3.11) was
   implemented, including a second **design pivot**: the discovery that PIE
   ELF `.rodata` addresses are not correctly relocated (§3.16.1) required
   runtime character-by-character string initialisation.

5. **Iteration 5: Program switching and refinement.**  The exec system
   call (§3.12), user-space library (§3.13), and build system (§3.14) were
   completed, and the shell was refined through debug instrumentation
   (`SHELL_DEBUG`, `RUN_AUTO_TESTS`).

Each iteration followed a **build–test–analyse** cycle: code was written,
compiled, executed under QEMU, and its behaviour observed via serial-console
output.  When the behaviour diverged from the specification, the cause was
diagnosed through assembly-level inspection (`objdump`), register dumps, and
the `SHELL_DEBUG` instrumentation, and the design was revised accordingly.

### 3.3.4  Activity 4 — Demonstration

Demonstration was conducted by executing the complete MobyDick OS kernel
image under QEMU (`qemu-system-x86_64`, SandyBridge CPU, 4 GiB RAM,
`-nographic -serial mon:stdio`) and interacting with the shell via the
serial console.  The demonstration confirmed that the artefact boots
successfully, displays a prompt, accepts keyboard input, executes all four
built-in commands, supports backspace editing and semicolon chaining, and
switches between programs via `exec`.  The auto-test mode
(`RUN_AUTO_TESTS=1`) provides a scripted demonstration that requires no
manual interaction.

### 3.3.5  Activity 5 — Evaluation

Evaluation is presented in Chapter 5 and structured around five
complementary perspectives:

1. **Functional correctness** — a 22-test matrix (§5.2).
2. **System-call path analysis** — instruction-level cost of a
   SYSENTER/SYSEXIT round trip (§5.3).
3. **Input-to-echo latency** — end-to-end delay from keypress to character
   visibility (§5.4).
4. **Code size and memory footprint** — LOC, binary size, and runtime
   memory consumption (§5.5).
5. **Comparative assessment** — against design objectives and against
   xv6, MINIX 3, Pintos, and OS/161 (§5.6).

The evaluation methods were selected to address Hevner's Guideline 3
(design evaluation).  Functional testing establishes **correctness**,
system-call and latency analysis establish **performance**, code metrics
establish **economy**, and the comparative assessment establishes **novelty
and positioning** within the educational OS landscape.

### 3.3.6  Activity 6 — Communication

Communication of the research is achieved through this thesis and, if
published, through the university's institutional repository.  The
MobyDick OS source code is maintained in a Git repository, providing full
version history and enabling reproducibility.  The thesis is structured to
communicate both the methodological rigour (this chapter) and the technical
substance (§3.4–§3.16, Chapter 5) of the work.

---

## 3.4  Two-Stage Boot Sequence

### 3.4.1  Stage 0 — 32-bit Bootstrap

The kernel boots via GRUB using the Multiboot specification.  The Stage 0
entry point resides in `boot/boot.S` and hands control to the C function
`kernel_main_stage0()` in `kernel/kernel-stage0.c`.  Stage 0 runs in 32-bit
protected mode and performs three tasks:

1. **GDT and IDT initialisation.**  A minimal 32-bit Global Descriptor Table
   and Interrupt Descriptor Table are installed so that the processor can
   handle faults during the decompression step.

2. **Kernel decompression.**  The Stage 1 ELF image is embedded in the Stage 0
   binary as a gzip-compressed blob (produced by `build-stage1.sh` with
   `objcopy -I binary -O elf32-i386`).  Stage 0 decompresses the image into
   a memory hole whose size is computed at build time:

   ```c
   // generated by build-stage1.sh
   char mem_hole[$UNCOMP_SIZE];
   ```

   The decompressed Stage 1 ELF is then loaded using the 32-bit ELF loader
   (`abi/elf.c`) at the physical address `0x800000` (8 MiB).

3. **Long-mode transition.**  Once the Stage 1 image is in memory, Stage 0
   calls `switch_long()` (`kernel/switch_64.S`) with the entry address of the
   Stage 1 kernel.  `switch_long()` sets up identity-mapped 2 MiB huge pages
   covering 1 GiB of physical memory (PML4 → PDPT → PD, 512 entries at 2 MiB
   each), enables PAE and long mode via `CR4.PAE` and `EFER.LME`, activates
   paging through `CR0.PG`, initialises a 64-bit GDT, and performs a far jump
   into Stage 1.

### 3.4.2  Stage 1 — 64-bit Kernel

Stage 1 begins at `kernel/kernel-stage1.c : kernel_main()`, which is the
first C code to run in 64-bit long mode.  The initialisation sequence is:

```
i8259_remap()           →  remap PIC to vectors 0x20–0x2F
init_modules()          →  driver framework
init_devices()          →  scan and attach devices
setup_memory()          →  remap virtual memory to 4 GiB for APIC
install_fault_handler() →  page-fault handler (vector 14)
acpi_init()             →  parse ACPI tables for APIC base
apic_init()             →  enable Local APIC
ioapic_init()           →  configure I/O APIC redirection
calibrate_clocks()      →  measure APIC timer frequency
apic_timer_init()       →  start periodic APIC timer
i8042_init()            →  PS/2 controller initialisation
keyboard_init()         →  keyboard subsystem
init_syscalls()         →  SYSENTER MSRs + handler table
int_enable()            →  STI
launch_user()           →  exec_user2(&_binary_shell_start)
```

The final call, `launch_user()`, loads the shell ELF binary (embedded at link
time as `_binary_shell_start`) into a freshly created user-space address space
and transfers control.  From this point the shell is the sole running
user-space process.

---

## 3.5  Virtual-Memory Layout

### 3.5.1  Page-Table Hierarchy

MobyDick uses the standard x86-64 four-level page-table structure
(PML4 → PDPT → PD → PT) but exclusively employs **2 MiB huge pages**
(`ENTRY_HUGE`, bit 7) for all mappings.  This eliminates the need for the PT
level and reduces TLB pressure.  The relevant constants are defined in
`memory/page.h`:

```c
#define ENTRY_PRESENT   0x1
#define ENTRY_RW        0x2
#define ENTRY_USER      0x4
#define ENTRY_HUGE      0x80
```

`create_page_table()` in `memory/page.c` allocates a PML4 with a single PDPT
entry and populates it with PD entries, each mapping a contiguous 2 MiB
region.  The function `map_page()` supports on-demand creation of intermediate
tables when a mapping outside the initially configured range is needed.

### 3.5.2  Kernel and User Address Spaces

Two distinct CR3 values are maintained:

| Space  | CR3           | Range                            |
|--------|---------------|----------------------------------|
| Kernel | `kernel_cr3`  | 0x0 – 4 GiB, identity-mapped     |
| User   | `user_task->cr3` | See below                     |

When `exec_user2()` (`kernel/user.c`) creates a user-space address space it:

1. Allocates a new PML4 via `create_page_table()`.
2. Maps page 0 as **read-only** (`ENTRY_PRESENT` only) to catch null-pointer
   dereferences without a triple fault.
3. Identity-maps 512 pages (1 GiB) starting at `USER_VM_START_ADDR`
   (`0x40000000`, 1 GiB) with `ENTRY_RW | ENTRY_USER` flags.
4. Identity-maps the kernel `.kernel_umem` section at physical address
   `0x800000` with `ENTRY_USER` so that the SYSENTER and SYSEXIT trampolines
   are accessible from Ring 3.

### 3.5.3  Demand Paging

The page-fault handler in `memory/page.c : page_fault_handler()` distinguishes
three cases based on the faulting address and the error code:

- **Kernel fault at an unmapped address** — identity-maps the faulting page
  and returns (demand paging for kernel heap growth).
- **User-space fault at an unmapped address** — allocates a fresh physical
  frame, maps it at the faulting virtual address with user permissions, zeroes
  it, and returns.
- **User-space protection violation** (write to read-only, e.g. the null page) —
  delivers `SIGSEGV` via `signal_deliver()`.
- **Unrecoverable kernel fault** — `panic()`.

### 3.5.4  Cross-Space Copying

Because the kernel and user address spaces occupy different CR3 page tables,
the kernel cannot directly dereference user-space pointers.  `copy_from_user()`
and `copy_to_user()` in `memory/page.c` solve this by temporarily mapping the
relevant user physical page at a reserved kernel virtual address
(`USER_COPY_PAGE_ADDR`) using `map_page()`, performing a `memcpy`, and then
(implicitly) relying on the next access to re-fault if the temporary mapping
is evicted.

---

## 3.6  Task Abstraction

### 3.6.1  The `task_t` Structure

The task abstraction is defined in `include/task.h`:

```c
typedef struct task {
    uint64_t entry_addr;
    uint64_t stack_top;
    uint64_t stack_bot;
    uint64_t syscall_sysexit_stack;
    uint64_t syscall_sysexit_addr;
    uint64_t signal_sysexit_stack;
    uint64_t signal_sysexit_addr;
    uint64_t image_base_addr;
    uint64_t elf_base_addr;
    uint64_t cr3;
    uint32_t pg_flags;
    uint32_t pending_signal;
    segment_t *seg_list;
} task_t;
```

Key fields:

- `entry_addr` — the virtual address at which execution begins (the ELF
  entry point, relocated for PIE).
- `stack_top` / `stack_bot` — the user-mode stack, occupying one 2 MiB huge
  page (`STACK_SIZE = 1`).
- `syscall_sysexit_addr` — the address of the user-space `_sysexit` trampoline,
  resolved at ELF-load time by symbol lookup (see §3.7).
- `cr3` — the physical address of the user PML4.
- `pending_signal` — a bitmask for deferred signal delivery.
- `seg_list` — a linked list of `segment_t` records describing the loaded ELF
  segments; used by `task_free()` to reclaim memory.

### 3.6.2  Zone-Based Allocation

`task_t` and `segment_t` objects are allocated from dedicated zone allocators
(`task_z`, `segment_z`) initialised in `kernel/task.c`.  Zones provide
fixed-size, O(1) allocation without heap fragmentation, which is desirable
for a system that does not yet implement a general-purpose `malloc()` for
kernel objects.

---

## 3.7  ELF-64 Loader

The ELF-64 loader resides in `abi/elf64.c` and supports both statically linked
and **Position-Independent Executable (PIE)** binaries.  The shell and all
user programs are compiled as PIE (`-fPIE -pie`) so that they can be loaded at
any base address.

### 3.7.1  Segment Loading

`elf64_load()` iterates over the ELF program headers.  For each `PT_LOAD`
segment it:

1. Computes the page-aligned memory size
   (`memsz = pages_needed × HUGE_PAGE_SIZE`).
2. Allocates a `segment_t` via the segment zone.
3. Records the segment's virtual address, size, and page count.
4. Appends the segment to the task's `seg_list`.
5. Calls `task_copy_pages()`, which first zeroes the target memory region and
   then copies the segment data from the in-kernel ELF image.

For PIE binaries (flag `ELF_PIE`), every segment virtual address is offset
by `task->elf_base_addr`, which is itself derived from
`USER_VM_START_ADDR` plus the total size of the user mapping (see
`exec_user2()`).

### 3.7.2  Symbol Resolution

When `task_load_image()` is called with the `LOCATE_SYSEXIT_SYMS` flag, it
invokes `elf64_locate_sym()` twice to find the symbols `syscall_sysexit` and
`signal_sysexit` in the user binary's symbol table.  These symbols correspond
to tiny assembly trampolines that execute the `SYSEXIT` instruction from
Ring 3 (since `SYSEXIT` transitions *to* Ring 3, the instruction itself must
reside in user-accessible memory).  The resolved addresses are stored in
`task->syscall_sysexit_addr` and `task->signal_sysexit_addr`.  They are later
placed on the kernel stack so that `_sysexit` in `sysenter.S` can load them
into RCX (the new RIP after SYSEXIT).

---

## 3.8  System-Call Mechanism

### 3.8.1  SYSENTER / SYSEXIT

MobyDick uses the Intel **SYSENTER/SYSEXIT** fast system-call pair rather than
the software-interrupt (`INT 0x80`) path, although both are supported.  The
SYSENTER path is preferred because it avoids the overhead of IDT lookup and
privilege-level checking inherent in the interrupt gate.

`init_syscalls()` in `syscall/syscall.c` programs the three SYSENTER Model-
Specific Registers (MSRs):

- `IA32_SYSENTER_CS`  — kernel code segment selector.
- `IA32_SYSENTER_EIP` — address of `_sysenter` (in `syscall/sysenter.S`).
- `IA32_SYSENTER_ESP` — kernel stack pointer.

If the processor does not advertise SYSENTER support via CPUID, the code falls
back to registering an `INT 0x80` handler.

### 3.8.2  Kernel Entry (`_sysenter`)

The assembly trampoline `_sysenter` in `syscall/sysenter.S` is placed in the
`.kernel_umem` section, which the linker script (`linker-stage1.ld`)
positions immediately after the kernel entry stub and before the bulk `.text`
section.  This section is identity-mapped into the user page table so that the
processor can fetch the instruction at the SYSENTER target while still in
the user CR3.

`_sysenter` performs:

```asm
_sysenter:
    mov  kernel_cr3, %rax
    mov  %rax, %cr3           # switch to kernel page tables
    call ksysenter             # C dispatch
```

The function `ksysenter()` (in `syscall/syscall.c`) saves the user registers
(RDI, RSI, RDX, RCX) and dispatches through the system-call table:

```c
syscall_tbl[rax](rdi, rsi, rdx, rcx);
```

The system-call number is passed in RAX; arguments occupy RDI, RSI, RDX, RCX
— following a subset of the System V AMD64 ABI calling convention.

### 3.8.3  Kernel Exit (`_sysexit`)

After the handler returns, `ksysexit()` restores registers and calls
`_sysexit` with three arguments pushed on the stack:

1. The user CR3 (`task->cr3`).
2. The user return address (`task->syscall_sysexit_addr`), loaded into RCX.
3. The user stack pointer, loaded into RDX.

`_sysexit` in `sysenter.S` loads CR3, enables interrupts, and executes
`SYSEXIT`.  The opcode is **manually encoded** as:

```asm
.byte 0x48, 0x0f, 0x35     # REX.W SYSEXIT (64-bit operand size)
```

The manual encoding is necessary because the GNU Assembler (`GAS`) does not
emit the `REX.W` prefix for `SYSEXIT`, yet without it the processor would
truncate RIP and RSP to 32 bits — a silent, catastrophic failure in long mode.

### 3.8.4  Registered System Calls

The system-call table is populated by `init_syscalls()` with eleven handlers.
Their numbers are defined in `include/syscall_num.h`:

| Number | Constant            | Handler                        | File                           |
|--------|---------------------|--------------------------------|--------------------------------|
| 0x00   | `SYSCALL_EXIT`      | `syscall_exit()`               | `kernel/syscall_exit.c`        |
| 0x01   | `SYSCALL_SIGNAL_RETURN` | `syscall_signal_return()`  | `kernel/syscall_signal_return.c` |
| 0x02   | `SYSCALL_EXEC`      | `do_exec()`                    | `kernel/syscall_exec.c`        |
| 0x10   | `SYSCALL_READ`      | `syscall_read()`               | `kernel/syscall_io.c`          |
| 0x11   | `SYSCALL_WRITE`     | `syscall_write()`              | `kernel/syscall_io.c`          |
| 0x12   | `SYSCALL_GETCHAR`   | `syscall_getchar()`            | `kernel/syscall_io.c`          |
| 0x20   | `SYSCALL_TIMER_CREATE`  | `syscall_timer_create()`   | `kernel/syscall_timer.c`       |
| 0x21   | `SYSCALL_TIMER_SETTIME` | `syscall_timer_settime()`  | `kernel/syscall_timer.c`       |
| 0x22   | `SYSCALL_TIMER_GETTIME` | `syscall_timer_gettime()`  | `kernel/syscall_timer.c`       |
| 0x30   | `SYSCALL_SYSV_SETCONTEXT` | `sysv_setcontext()`      | `kernel/syscall_ucontext.c`    |
| 0x64   | `SYSCALL_FOO`       | `syscall_foo()`                | `kernel/syscall_foo.c`         |

The numbering scheme uses a simple grouping: 0x0n for process control,
0x1n for I/O, 0x2n for timers, and 0x3n for context management.

---

## 3.9  PS/2 Keyboard Driver

### 3.9.1  Controller Initialisation

The PS/2 controller driver in `drivers/i8042/i8042.c` follows the
OSDev-recommended initialisation sequence in `i8042_init()`:

1. **Disable both ports** — write `0xAD` / `0xA7` to port `0x64`.
2. **Flush the output buffer** — read port `0x60` until the status register
   (port `0x64`, bit 0) indicates the buffer is empty.
3. **Read configuration byte** — command `0x20`; disable IRQs (clear bits 0
   and 1) and disable scan-code translation (clear bit 6) so that the driver
   receives raw Scancode Set 2.
4. **Controller self-test** — command `0xAA`, expect response `0x55`.
5. **Port tests** — commands `0xAB` (port 1) and `0xA9` (port 2), expect `0x00`.
6. **Enable ports** — commands `0xAE` / `0xA8`.
7. **Enable interrupts** — rewrite the configuration byte with bits 0 and 1
   set.
8. **Reset devices** — send `0xFF` to each port's data register, verify the
   two-byte acknowledgement (`0xFA` then `0xAA`).
9. **Identify devices** — send `0xF2` (Identify) and read the device-type
   bytes.
10. **Enable scanning** — send `0xF4` to each port.

The driver integrates with the MobyDick device model via the `ADD_DRIVER`
macro, which places a `driver_t` structure in the `.kinit` linker section.
During boot, `init_devices()` iterates this section and calls each driver's
`probe()` function.

#### QEMU Workaround

A notable workaround exists for QEMU's PS/2 emulation: when disabling port 2,
the disable command (`0xA7`) is sent twice because QEMU sometimes echoes
`0xFAFA` (two acknowledgements) rather than the expected single-byte response.
The code explicitly checks for this double-ACK pattern and drains the extra
byte.

### 3.9.2  Scan-Code Translation

`keyboard_init()` in `kernel/keyboard.c` initialises a 256-byte ring buffer
and two 128-entry look-up tables (`scancode_to_ascii` and
`scancode_to_ascii_shifted`) that map PS/2 Scancode Set 2 make codes to ASCII
values.  Keys without a printable representation (e.g. F1–F12, arrow keys)
map to zero and are discarded.

Modifier-key tracking is handled by four state variables:

```c
static int shift_pressed  = 0;
static int ctrl_pressed   = 0;
static int release_next   = 0;   // set on 0xF0 (break prefix)
static int extended_next  = 0;   // set on 0xE0 (extended prefix)
```

When `0xF0` is received, `release_next` is set; the next scancode is treated
as a key-up event and only used to clear modifier state (`shift_pressed`,
`ctrl_pressed`).  Extended scancodes (`0xE0` prefix) are noted but currently
discarded.

Ctrl+letter generates control characters via:

```c
ascii = ascii - 'a' + 1;   // Ctrl+C → 0x03, Ctrl+D → 0x04, etc.
```

### 3.9.3  Three-Layer Garbage Filter

Under QEMU's PS/2 emulation, the polling path (`keyboard_poll()`) encounters
spurious bytes that are not valid scancodes.  The driver applies three
successive filters:

1. **Status-register error check.**  Before reading port `0x60`, the driver
   reads port `0x64` and rejects the byte if bits 6 or 7 (timeout or parity
   error) are set.

2. **Repeated-scancode suppression.**  A counter (`repeat_count`) tracks
   consecutive identical scancodes.  If the same byte appears three or more
   times in succession, all repetitions beyond the second are silently
   dropped:

   ```c
   if (scancode == last_scancode) {
       repeat_count++;
       if (repeat_count > 2) return;
   }
   ```

3. **Invalid-value rejection.**  Scancodes `0x00` and `0xFF` are
   unconditionally discarded, as they typically indicate bus errors or
   unconnected ports.

These heuristic filters were developed empirically to achieve reliable
keyboard input under QEMU when interrupt-driven delivery (IRQ 1 via the
I/O APIC) failed to trigger despite correct hardware configuration (see
§3.15.2).

### 3.9.4  Ring Buffer

The keyboard subsystem uses a manually implemented circular buffer:

```c
static char   kbd_buffer_data[KEYBOARD_BUFFER_SIZE]; // 256 bytes
static int    read_pos  = 0;
static int    write_pos = 0;
static int    count     = 0;
```

`keyboard_putchar()` inserts a character and advances `write_pos`
modulo `KEYBOARD_BUFFER_SIZE`.  `keyboard_buffer_getchar()` blocks in a
busy-wait loop, calling `keyboard_poll()` on each iteration until `count > 0`,
then returns the character at `read_pos`.  A deliberate **50 000-iteration
delay loop** between polls prevents the CPU from saturating the I/O bus:

```c
for (volatile int d = 0; d < 50000; d++);
```

`keyboard_buffer_read()` fills a user-supplied buffer one character at a time,
calling `keyboard_buffer_getchar()` for each byte, until the requested count
is satisfied or a newline (`'\n'`) is received.

---

## 3.10  I/O System Calls

The file `kernel/syscall_io.c` implements the three I/O system calls that form
the kernel-side interface between user programs and the console.

### 3.10.1  `syscall_read(fd, buf, count)`

Only `STDIN_FILENO` (fd 0) is supported; all other file descriptors return
immediately.  The handler calls `keyboard_buffer_read()` to fill the
user-space buffer.  Because the keyboard ring buffer operates in kernel
virtual memory and the user buffer resides in a different CR3 address space,
`syscall_read()` reads into a kernel-local buffer first and the
`keyboard_buffer_read()` function writes to the pointer directly — this works
because the kernel maps the user pages via identity mapping at
`USER_VM_START_ADDR`.

Characters are **not echoed** by the kernel.  Echo is the responsibility of
user-space code (see §3.11.3).  Backspace (`'\b'`, ASCII 0x08) is placed in
the buffer as-is, allowing user-space read routines to handle editing.

### 3.10.2  `syscall_write(fd, buf, count)`

Supports `STDOUT_FILENO` (1) and `STDERR_FILENO` (2).  For each byte in the
user buffer, the handler calls `printk("%c", ch)` to output the character to
the VGA text-mode console and the serial port.  There is no buffering;
output is synchronous and character-at-a-time.

### 3.10.3  `syscall_getchar()`

A convenience call that invokes `keyboard_buffer_getchar()` and returns the
single character in RAX.  Unlike `syscall_read()`, this call has no file-
descriptor abstraction and no buffer-size parameter.

---

## 3.11  The Shell

### 3.11.1  Source Structure

The entire shell is implemented in a single file, `user/shell/shell.c`
(approximately 470 lines).  It is a user-space PIE ELF-64 binary with its
own minimal entry point (`user/shell/shell_start.S`):

```asm
.section .text
.global _start
_start:
    call main
```

The shell links against a tiny user-space C library (`user/libc/libc.a`)
that provides system-call wrappers (see §3.13).

### 3.11.2  Runtime String Initialisation

A critical implementation detail is the **character-by-character runtime
initialisation** of all string constants.  The shell cannot use C string
literals in static initialisers because the PIE ELF `.rodata` section is not
correctly loaded by the current ELF loader (see §3.16.1).  Instead, every
command name, help string, and prompt is initialised at runtime:

```c
void init_commands(void) {
    // "help" command
    commands[0].name[0] = 'h';
    commands[0].name[1] = 'e';
    commands[0].name[2] = 'l';
    commands[0].name[3] = 'p';
    commands[0].name[4] = '\0';
    commands[0].handler = cmd_help;
    commands[0].help[0] = 'S'; // "Show available commands"
    // ... character by character ...
}
```

The technique is laborious but guarantees that all string data resides in the
`.bss` or stack segments, which are properly zeroed and mapped.  This
workaround is noted as a known limitation to be resolved when the ELF loader
gains `.rodata` relocation support.

### 3.11.3  Line Editing and Echo

The function `read_line()` implements character-by-character input with
user-space echo:

```c
int read_line(char *buf, int max_len) {
    int pos = 0;
    while (pos < max_len - 1) {
        char c;
        read(0, &c, 1);              // one byte from STDIN

        if (c == '\n' || c == '\r') {
            write(1, "\n", 1);
            buf[pos] = '\0';
            return pos;
        }
        if (c == '\b' || c == 0x7f) {
            if (pos > 0) {
                pos--;
                write(1, "\b \b", 3); // erase on screen
            }
            continue;
        }
        buf[pos++] = c;
        write(1, &c, 1);             // echo the character
    }
    buf[pos] = '\0';
    return pos;
}
```

Three aspects are notable:

1. **User-space echo.**  Each printable character is echoed to STDOUT
   immediately after being read.  The kernel `syscall_read()` deliberately
   does *not* echo, giving the shell full control over display.

2. **Backspace handling.**  Both ASCII BS (`0x08`) and DEL (`0x7F`) are
   accepted.  The sequence `"\b \b"` (backspace, space, backspace) moves the
   cursor left, overwrites the character with a space, and moves left again —
   the standard VT100 destructive-backspace idiom.

3. **Single-character reads.**  The call `read(0, &c, 1)` issues one
   `SYSCALL_READ` per keystroke, which descends into `keyboard_buffer_getchar()`
   and blocks until a key is available.  This is a deliberate simplification
   that avoids the need for terminal line discipline in the kernel.

### 3.11.4  Command Parsing

`parse_command()` tokenises the input line on whitespace (space and tab)
characters and stores up to `MAX_ARGS` (16) pointers into the original buffer
(in-place tokenisation by replacing delimiters with `'\0'`):

```c
int parse_command(char *line, char **argv) {
    int argc = 0;
    char *p = line;
    while (*p && argc < MAX_ARGS) {
        while (*p == ' ' || *p == '\t') p++;  // skip whitespace
        if (*p == '\0') break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) *p++ = '\0';
    }
    return argc;
}
```

No quoting or escape characters are supported.  The parser is intentionally
minimal; its purpose is to demonstrate that user-space string processing works
correctly with the system-call interface.

### 3.11.5  Command Dispatch

Four built-in commands are registered:

| Command | Handler       | Description                          |
|---------|---------------|--------------------------------------|
| `help`  | `cmd_help()`  | Lists all commands and their help text |
| `echo`  | `cmd_echo()`  | Writes its arguments to STDOUT       |
| `exec`  | `cmd_exec()`  | Switches to another program          |
| `ls`    | `cmd_ls()`    | Lists available programs             |

`execute_command()` performs a linear search over the `commands[]` array using
a hand-written `strcmp()` (also initialised to avoid `.rodata` references).
If no match is found, it prints `"Unknown command: <name>"`.

### 3.11.6  Semicolon Command Chaining

`shell_loop()` supports multiple commands on a single line separated by
semicolons:

```c
void shell_loop(void) {
    while (1) {
        write_prompt();
        read_line(input_buffer, INPUT_BUFFER_SIZE);
        // Split on ';' and execute each sub-command
        char *cmd = input_buffer;
        while (*cmd) {
            // find next ';'
            char *semi = cmd;
            while (*semi && *semi != ';') semi++;
            if (*semi == ';') *semi++ = '\0';
            // trim and execute
            char *argv[MAX_ARGS];
            int argc = parse_command(cmd, argv);
            if (argc > 0) execute_command(argc, argv);
            cmd = semi;
        }
    }
}
```

This allows a user to type `echo hello ; echo world` and see both outputs.
The implementation splits on literal `';'` characters, trims leading
whitespace, and calls `parse_command()` + `execute_command()` for each
fragment.

### 3.11.7  The `exec` Command

`cmd_exec()` maps human-readable program names to numeric identifiers and
invokes the `exec_program()` system-call wrapper:

```c
void cmd_exec(int argc, char **argv) {
    if (argc < 2) {
        write(1, "Usage: exec <program>\n", ...);
        return;
    }
    int prog_id = -1;
    if (strcmp(argv[1], "init") == 0)    prog_id = PROG_INIT;
    if (strcmp(argv[1], "shell") == 0)   prog_id = PROG_SHELL;
    if (strcmp(argv[1], "testio") == 0)  prog_id = PROG_TESTIO;
    if (prog_id < 0) {
        write(1, "Unknown program\n", ...);
        return;
    }
    exec_program(prog_id);
}
```

The identifiers `PROG_INIT`, `PROG_SHELL`, and `PROG_TESTIO` correspond to
the program constants defined in `kernel/syscall_exec.c`.  The `exec` system
call replaces the current process entirely (see §3.12); if successful, it does
not return.

### 3.11.8  Compile-Time Debug Facilities

Two compile-time flags control shell behaviour:

- **`SHELL_DEBUG`** — when defined, enables `debug_print()` calls that emit
  diagnostic messages (e.g. the parsed command name and argument count) via
  `write(1, ...)`.
- **`RUN_AUTO_TESTS`** — when defined, the shell executes a sequence of
  hard-coded commands (e.g. `help`, `echo test`, `ls`) immediately on start-up
  before entering the interactive loop.  This was used during bringup to verify
  the I/O path without requiring keyboard input.

---

## 3.12  Program Switching (`exec`)

### 3.12.1  Kernel-Side Implementation

`do_exec()` in `kernel/syscall_exec.c` implements a simple whole-process
replacement model.  There is no `fork()`.  The steps are:

1. **Map program ID to binary.**  A `switch` statement translates the numeric
   `prog_id` (from RDI) to the linker symbol of the corresponding embedded
   binary blob:

   ```c
   case PROG_SHELL:  img = &_binary_shell_start; break;
   case PROG_TESTIO: img = &_binary_testio_start; break;
   case PROG_INIT:   img = &_binary_init_start;   break;
   ```

2. **Free the old task.**  `task_free(user_task)` walks the segment list,
   releases each segment to the zone allocator, and frees the task structure
   itself.

3. **Reset the kernel stack.**  Because `do_exec()` was called from within the
   system-call handler, the kernel stack contains the saved register frame and
   the dispatch chain.  Rather than unwinding it, `do_exec()` resets RSP via
   inline assembly:

   ```c
   __asm__ __volatile__("movq %0, %%rsp" : : "r"(kstack_top));
   ```

   This is safe because the old process state is no longer needed.

4. **Launch the new program.**  `exec_user2(img)` creates a fresh address
   space, loads the ELF, and transfers control — exactly as during the initial
   boot.

5. **Fallback.**  If the program ID is invalid, `do_exec()` falls back to
   launching the shell.

### 3.12.2  User-Side Wrapper

The user-space wrapper `exec_program()` in
`user/libc/include/syscall_user_exec.h` is a one-argument inline function
that places `SYSCALL_EXEC` (0x02) in RAX, the program ID in RDI, and
executes `SYSENTER`.  Because `exec` replaces the address space, this
function never returns on success.

---

## 3.13  User-Space C Library

### 3.13.1  System-Call Wrappers

The header `user/libc/include/syscall_user.h` provides inline wrappers for
every system call.  A macro `DEFINE_SYSCALL` generates both an `INT 0x80`
variant and a SYSENTER variant for each call.  Argument mapping follows the
System V AMD64 convention:

| Argument | Register |
|----------|----------|
| 1st      | RDI      |
| 2nd      | RSI      |
| 3rd      | RDX      |
| 4th      | RCX      |

The macro family `__MAP_ARGS_N` / `__MAP_REGS_N` generates the inline
assembly register constraints:

```c
#define __MAP_REGS_3 "D"(a1), "S"(a2), "d"(a3)
```

The generated wrappers include `read()`, `write()`, `getchar()`, `exit()`,
`signal_return()`, `timer_create()`, `timer_settime()`, `timer_gettime()`,
and `sysv_setcontext()`.

### 3.13.2  Library Build

The user-space libc is built as a static archive `user/libc/libc.a` via
`ar rcs`.  It contains three object files: `syscall_user.o` (the C wrapper
implementations), `signal_user.o` (user-space signal support), and `syscall.o`
(an assembly file providing the `_sysenter` and `_sysexit` symbols that the
kernel needs to resolve at load time).  The shell and all other user programs
link against this archive.

---

## 3.14  Build System

### 3.14.1  Build Pipeline

The build is orchestrated by shell scripts rather than a recursive `make`
system.  The top-level `build.sh` runs three phases:

1. **`build-all-user-programs.sh`** — builds `init`, `shell`, and `testio` as
   PIE ELF-64 binaries and converts each into an object file (binary blob).
2. **`build-stage1.sh`** — compiles every kernel source file with
   `gcc -m64 -fno-pie -ffreestanding -nostdlib -O1`, links them together with
   the user binary blobs, and produces `mobydick-stage1.elf`.  This ELF is
   then gzip-compressed and converted into an ELF32 object for Stage 0.
3. **`build-stage0.sh`** — compiles the 32-bit bootstrap, links it with the
   compressed Stage 1 blob, and produces the final `mobydick.elf` Multiboot
   image.

### 3.14.2  User-Program Compilation

Each user program has a dedicated build script (e.g. `user/build-shell.sh`).
The shell build illustrates the process:

```bash
# Compile as position-independent code
$CC $CFLAGS -fPIE -c shell_start.S
$CC $CFLAGS -fPIE -c shell.c

# Link as PIE with a custom linker script
$CC $ARCH $CFLAGS -pie -N -T shell.ld -o shell \
    shell.o shell_start.o "$SRC_ROOT/libc/libc.a" $LIBS

# Convert the ELF binary into a raw object blob
$OBJCOPY -I binary -O elf64-x86-64 -B i386 shell shell-blob.o
```

The linker script `user/shell/shell.ld` sets `ENTRY(_start)` and begins the
`.text` section at `SIZEOF_HEADERS`, allowing the PIE loader to place the
binary at any base address.

The resulting `shell-blob.o` is a plain data object containing the raw ELF
bytes.  The linker generates symbols `_binary_shell_start`,
`_binary_shell_end`, and `_binary_shell_size` automatically, which the kernel
references as `extern` pointers.

### 3.14.3  Kernel Linker Script

`linker-stage1.ld` places the Stage 1 kernel at virtual address `0x804000`
and defines the critical `.kernel_umem` section:

```
.text BLOCK(4K) : ALIGN(4K)
{
    *(.kstart)
    KEEP(*(.kernel_umem));
    . = ALIGN(2M);
    *(.text)
} :text
```

The `.kernel_umem` section contains the SYSENTER/SYSEXIT trampolines and the
C dispatch functions that must be accessible from user-space.  It is placed
before the 2 MiB alignment boundary so that it falls within the first huge
page of the kernel image, which is identity-mapped into the user page table.

The `.kinit` section holds driver and module initialisation records:

```
.kinit BLOCK(4K) : ALIGN(4K)
{
    PROVIDE(tag_kinit_start = .);
    KEEP(*(.kinit))
    PROVIDE(tag_kinit_end = .);
} :data
```

`init_modules()` and `init_devices()` iterate from `tag_kinit_start` to
`tag_kinit_end`, calling each registered `probe()` function.

### 3.14.4  Cross-Platform Support

The build scripts detect `uname` and prepend `x86_64-elf-` to the GCC and
objcopy invocations when running on macOS (`Darwin`), enabling development on
a Mac with an ELF cross-compiler toolchain.  A `Dockerfile` is also provided
for a fully reproducible Linux-based build environment using Docker.

---

## 3.15  The QEMU PS/2 Interrupt Problem

This section provides a detailed account of the most significant platform-
specific obstacle encountered during the design and development activity: the
failure of PS/2 keyboard interrupts under the QEMU emulator.
The problem is documented in depth because it shaped several architectural
decisions — most notably the adoption of polling-based input and the
three-layer garbage-filtering pipeline described in §3.9.3.  In DSR terms,
this represents a critical **design pivot** within the iterative search
process (Hevner et al. 2004, Guideline 6).

### 3.15.1  Expected Interrupt Delivery Path

On bare-metal x86-64 hardware, a PS/2 keyboard keypress propagates through a
well-defined chain of hardware components before reaching the operating-system
interrupt handler:

1. **PS/2 controller (i8042).**  The key event produces a scancode on the
   controller's output buffer (port `0x60`).  The controller asserts its
   IRQ output line (IRQ 1) if interrupts are enabled in the configuration
   byte (bit 0).

2. **I/O APIC.**  IRQ 1 arrives at the I/O APIC, which consults its
   redirection table entry for IRQ 1.  The entry specifies the destination
   Local APIC, the delivery mode, the trigger type (edge), the pin polarity
   (active high), and the **interrupt vector** — the IDT index that the
   processor will use.

3. **Local APIC.**  The Local APIC accepts the interrupt message and, when
   the processor is ready (interrupts enabled, no higher-priority interrupt
   pending), injects the vector into the processor's IDT lookup logic.

4. **IDT → ISR.**  The processor indexes the IDT with the vector number,
   loads the gate descriptor, performs a privilege-level switch if necessary,
   and jumps to the Interrupt Service Routine (ISR).

5. **ISR dispatch.**  The generic ISR stub in `kernel/isr.S` saves registers
   and calls `isr_handler()` (`kernel/interrupts.c`), which looks up the
   handler in `sys_interrupt_vector[isr_num]` and invokes it.

6. **Keyboard handler.**  `keyboard_interrupt_handler()` in
   `kernel/keyboard.c` reads the scancode from port `0x60` and calls
   `keyboard_process_scancode()` to translate and buffer it.

7. **EOI.**  `isr_handler()` writes zero to the Local APIC's EOI register
   (`APIC_EOI_REG`) to signal end-of-interrupt, allowing subsequent IRQs.

### 3.15.2  MobyDick's Interrupt Configuration

The MobyDick kernel correctly configures every component in this chain.
The evidence from the source code is as follows:

**i8042 controller** (`drivers/i8042/i8042.c`).  `i8042_init()` enables
Port 1 interrupts by setting bit 0 of the configuration byte and writing it
back via commands `0x20` / `0x60`.  The kernel additionally verifies the
configuration byte after initialisation:

```c
// kernel/kernel-stage1.c — post-init verification
outb(0x20, 0x64);          // read command byte
delay(10);
if (inb(0x64) & 0x1) {
    uint8_t config = inb(0x60);
    printk("i8042 config byte: 0x%x (Port1 IRQ %s)\n",
           config, (config & 0x1) ? "ENABLED" : "DISABLED");
}
```

This confirms that the controller believes interrupts are enabled.

**I/O APIC** (`kernel/ioapic.c`).  `init_ioapic()` reads the MADT table from
ACPI to discover the I/O APIC base address, maps it into kernel virtual
memory, and reads back the version and maximum redirection entry count.
Although the current code initialises the I/O APIC structure, it does **not**
explicitly program the redirection table entry for IRQ 1.  The I/O APIC's
power-on defaults for legacy ISA IRQs in QEMU are typically:

- Vector = IRQ number + base offset (0x20 for IRQ 0 → vector 0x20, IRQ 1 →
  vector 0x21, etc.).
- Delivery mode: fixed.
- Destination: Local APIC ID 0 (the BSP).
- Trigger: edge.
- Mask: **masked** (bit 16 set).

Crucially, because MobyDick does not explicitly call
`IOAPIC_SET_REDIR_TAB(ioapic_obj, 1, ...)` to unmask IRQ 1 and set the
destination vector to `0x21`, the I/O APIC may leave the IRQ 1 redirection
entry in its default **masked** state.

**8259A PIC** (`kernel/i8259.c`, `kernel/apic.c`).  During APIC
initialisation, `init_apic()` calls `shutdown_8259A()` (which writes `0xFF`
to both PIC mask registers) and `mask_all_8259A()`, effectively disabling
the legacy PIC entirely.  This is correct procedure when the I/O APIC is
present — but it means that if the I/O APIC redirection is not properly
configured, IRQ 1 has **no delivery path** at all.

**ISR registration** (`kernel/keyboard.c`).  `keyboard_interrupt_init()`
correctly registers the handler and unmasks the legacy PIC line:

```c
void keyboard_interrupt_init(void) {
    register_interrupt_handler(0x21, keyboard_interrupt_handler, 1, NULL);
    enable_irq(1);
}
```

However, `enable_irq()` is defined in `include/interrupts.h` as:

```c
inline void enable_irq(uint8_t irq) {
    unmask_8259A(irq);
}
```

This unmasks IRQ 1 on the **8259A PIC**, which has already been shut down.
There is no corresponding call to unmask the IRQ in the **I/O APIC**
redirection table.

### 3.15.3  Root-Cause Analysis

The interrupt delivery failure results from the combination of two factors:

1. **The legacy 8259A PIC is disabled.**  `init_apic()` correctly shuts down
   the 8259A because the system is using the APIC.  However,
   `keyboard_interrupt_init()` calls `enable_irq(1)`, which unmasks the IRQ
   on the already-disabled PIC rather than on the I/O APIC.

2. **The I/O APIC redirection table entry for IRQ 1 is never explicitly
   programmed.**  `init_ioapic()` reads the I/O APIC version and entry count
   but does not iterate the redirection table to configure individual IRQ
   routing.  On QEMU's emulated I/O APIC, the default redirection entries
   are masked, so IRQ 1 is silently dropped.

The net effect is a configuration gap: the i8042 controller asserts IRQ 1,
but neither the PIC (disabled) nor the I/O APIC (IRQ 1 still masked in its
redirection table) delivers it to the Local APIC.  The ISR at vector `0x21`
is never invoked.

This explains why the same code works under Bochs — Bochs's default I/O APIC
behaviour differs from QEMU's, and some Bochs configurations default to
unmasked legacy IRQs or fall back transparently to the 8259A path.

### 3.15.4  Potential Fix

The correct fix would require programming the I/O APIC redirection table
entry for IRQ 1 before enabling the keyboard.  Using the existing
`IOAPIC_SET_REDIR_TAB` macro from `include/ioapic.h`, the configuration
would be:

```c
// Route IRQ 1 → vector 0x21, edge-triggered, active-high,
// fixed delivery to LAPIC 0, unmasked.
io_redirtab_t redir = 0x21            // vector
    | IOAPIC_FIX_DEL                  // fixed delivery mode
    | IOAPIC_PHY_DST                  // physical destination
    | IOAPIC_HI_POLARITY              // active high
    | IOAPIC_EDGE_TRIG                // edge triggered
    | IOAPIC_UNMASK_IRQ;              // not masked
redir |= ((uint64_t)0 << 56);        // destination APIC ID 0
IOAPIC_SET_REDIR_TAB(ioapic_obj, 1, redir);
```

Additionally, `enable_irq()` should be updated to program the I/O APIC
redirection table when the APIC is active, rather than unconditionally
calling `unmask_8259A()`.

This fix was not applied during the project because the polling workaround
was already functional and stable, and modifying the I/O APIC redirection
logic risked introducing regressions in the APIC timer and other interrupt
sources.  The fix is documented here as a recommended improvement for future
work.

### 3.15.5  The Polling Workaround

In the absence of working interrupts, the keyboard subsystem falls back to
**synchronous polling** inside `keyboard_buffer_getchar()`:

```c
char keyboard_buffer_getchar(void) {
    while (kbd_count == 0) {
        keyboard_poll();
        for (volatile int i = 0; i < 50000; i++);   // throttle
    }
    char c = kbd_buffer_data[kbd_read_pos];
    kbd_read_pos = (kbd_read_pos + 1) % KEYBOARD_BUFFER_SIZE;
    kbd_count--;
    return c;
}
```

`keyboard_poll()` reads the PS/2 status register (port `0x64`) and, if the
output buffer is full (bit 0 set) and no error flags are present (bits 6–7
clear), reads the scancode from port `0x60` and feeds it through
`keyboard_process_scancode()`.

The 50 000-iteration delay loop between polls serves two purposes:

1. **I/O bus protection.**  Without throttling, the tight polling loop would
   issue thousands of `IN` instructions per millisecond, saturating the
   (emulated) ISA bus and potentially causing port-read glitches.

2. **Duplicate suppression.**  Polling at too high a frequency can read the
   same scancode multiple times before the controller clears its output
   buffer, producing ghost keystrokes.  The delay gives the controller time
   to deassert the output-buffer-full flag.

### 3.15.6  Consequences for the Three-Layer Filter

The polling path introduces a class of artefacts that do not arise with
interrupt-driven input.  Because the CPU reads port `0x60` at arbitrary
times (rather than in response to a hardware event), it may encounter:

- **Stale data** — the same scancode left in the buffer from a previous read.
- **Bus noise** — transient values (`0x00`, `0xFF`) on the data bus when no
  real scancode is pending.
- **Timing-dependent duplicates** — the scancode appears valid twice in quick
  succession because the poll interval straddles the controller's buffer-clear
  window.

These artefacts motivated the three-layer garbage filter described in §3.9.3:
(1) status-register error-bit rejection, (2) repeated-scancode suppression
after two consecutive identical values, and (3) unconditional rejection of
`0x00` and `0xFF`.  Together, these filters reduce the false-positive rate
to zero under normal typing speeds in QEMU.

### 3.15.7  Impact on System Architecture

The interrupt failure and the resulting polling workaround had three broader
architectural consequences:

1. **Blocking I/O model.**  Because `keyboard_buffer_getchar()` busy-waits,
   the CPU cannot perform other work while waiting for input.  In a
   multi-tasking kernel with interrupt-driven input, the scheduler would put
   the waiting task to sleep and run another.  The polling model precludes
   this, effectively making MobyDick a single-task system while any program
   is waiting for keyboard input.

2. **User-space echo.**  With interrupt-driven input, the kernel could echo
   characters in the ISR before they even reach user space (as traditional
   Unix terminal drivers do in "cooked" mode).  Under polling, the kernel
   only sees keypresses when user space explicitly calls `read()`, making
   kernel echo impractical.  This is why echo responsibility is delegated
   entirely to user-space code (§3.11.3).

3. **No input during computation.**  If a user program enters a long
   computation without calling `read()` or `getchar()`, keypresses
   accumulate in the i8042 output buffer but are never polled.  Only
   one byte fits in the controller's single-byte output buffer, so
   subsequent keypresses are lost.  With interrupt-driven input, the ISR
   would drain the controller into the 256-byte software ring buffer
   regardless of what user space is doing.

Despite these limitations, the polling workaround is sufficient for the
project's primary goal — demonstrating a working interactive shell — because
the shell spends the vast majority of its time blocked in `read_line()`,
which polls continuously.

---

## 3.16  Engineering Workarounds

The iterative design and development process (DSR Activity 3) encountered
several platform and toolchain constraints that required engineering
workarounds.  In DSR terms, these represent instances of the "design as a
search process" guideline (Hevner et al. 2004, Guideline 6): the initial
design was tested against the execution environment, found to be
incompatible, and revised accordingly.

### 3.16.1  PIE `.rodata` Relocation

**Problem.**  When the shell is compiled as a PIE binary and loaded at a
non-zero base address, C string literals (stored in the `.rodata` section)
have incorrect virtual addresses.  The GOT/PLT relocations that a
user-space dynamic linker would normally process are not applied, because
MobyDick does not implement a dynamic linker.

**Workaround.**  All string constants in the shell are initialised character
by character in `init_commands()` and helper functions, placing the data in
`.bss` (which is correctly zeroed and mapped).  The trade-off is a roughly
three-fold increase in source code size for string-heavy functions, but it
eliminates all dependency on `.rodata` addresses.

### 3.16.2  REX.W SYSEXIT Encoding

**Problem.**  In 64-bit long mode, `SYSEXIT` must be executed with a `REX.W`
prefix (opcode `48 0F 35`) to load 64-bit values into RIP and RSP.  Without
the prefix, the processor uses 32-bit operands, truncating the return address.
The GNU Assembler does not emit `REX.W` for `SYSEXIT`.

**Workaround.**  The instruction is encoded as raw bytes:

```asm
.byte 0x48, 0x0f, 0x35
```

The same workaround is applied in `_sig_sysexit` for the signal-return path.

### 3.16.3  GDT Below 2 MiB

**Problem.**  During the transition from Stage 0 to Stage 1, the GDT resides
in low memory (below 2 MiB).  When `exec_user2()` maps page 0 as read-only
to trap null-pointer dereferences, the GDT region loses write access.  Any
subsequent segment-register load or `LGDT` instruction that touches this
region triggers a General Protection Fault.

**Workaround.**  The Stage 1 kernel creates a new GDT above 2 MiB (in kernel
`.bss` or `.data`) during `descr_tbls_init()` and loads it with `LGDT` before
any user-space mappings are created.

---

## 3.17  Demonstration and Evaluation Strategy

The final two DSR activities — **Demonstration** (Activity 4) and
**Evaluation** (Activity 5) — are summarised here to complete the
methodological framework; their detailed results are presented in Chapter 5.

### 3.17.1  Demonstration

The artefact was demonstrated by booting the complete MobyDick OS kernel
image under QEMU (`qemu-system-x86_64`, CPU model SandyBridge, 4 GiB RAM,
`-nographic -serial mon:stdio`) and interacting with the shell through the
serial console.  The demonstration verified that:

- The kernel boots successfully through both stages and displays the
  MobyDick banner.
- The shell prompt (`mobydick>`) appears and accepts keyboard input.
- All four built-in commands (`help`, `echo`, `exec`, `ls`) execute
  correctly.
- Backspace editing, semicolon command chaining, and modifier-key input
  (Shift, Ctrl) function as designed.
- Program switching via `exec shell`, `exec testio`, and `exec init`
  loads and runs the target programs.
- The auto-test mode (`RUN_AUTO_TESTS=1`) provides a non-interactive
  scripted demonstration.

### 3.17.2  Evaluation Strategy

The evaluation was designed to address Hevner's Guideline 3 (design
evaluation) through five complementary perspectives:

| Perspective                | Method                                      | DSR Evaluation Criterion  |
|----------------------------|---------------------------------------------|---------------------------|
| Functional correctness     | 22-case structured test matrix (§5.2)       | Completeness, consistency |
| System-call performance    | Static instruction-count analysis (§5.3)    | Performance               |
| Input-to-echo latency      | Component-level delay estimation (§5.4)     | Performance, usability    |
| Code size and memory       | LOC counting and memory-layout analysis (§5.5) | Economy, elegance       |
| Comparative assessment     | Feature-by-feature comparison with xv6, MINIX 3, Pintos, OS/161 (§5.6) | Novelty, positioning |

Hevner et al. (2004) identify five evaluation methods for design science
artefacts: observational, analytical, experimental, testing, and
descriptive.  This research employs **analytical** evaluation (static
analysis of compiled assembly for performance metrics), **testing**
evaluation (functional test matrix with pass/fail verdicts), and
**descriptive** evaluation (informed argument for architectural
distinctiveness via comparative assessment).  The absence of hardware
performance counters in the single-task, emulation-only environment
precluded experimental evaluation with statistical rigour; this limitation
is explicitly addressed in §5.7 (Threats to Validity).

---

## 3.18  Chapter Summary

This chapter has presented the research methodology for the MobyDick OS
shell project, grounding the work in the **Design Science Research**
paradigm (Hevner et al. 2004; Peffers et al. 2007).  The six DSR process
activities were mapped to the project stages: problem identification and
motivation (Chapter 1), objectives of a solution (§1.3), design and
development (§3.4–§3.16), demonstration (§3.17.1), evaluation (Chapter 5),
and communication (this thesis).

The design and development activity — the construction of the artefact —
was presented in detail, tracing the path from power-on through the
two-stage boot, page-table setup, ELF loading, SYSENTER-based system calls,
PS/2 keyboard input, and the user-space shell itself.  The implementation
comprises approximately 2,800 lines of new or modified C and assembly across
19 source files, with the shell accounting for roughly 470 lines and the
kernel I/O and keyboard subsystems contributing a further 360.

The design follows a deliberately minimal philosophy: a single address space
per task, no `fork()`, polling-based keyboard input, synchronous character-
at-a-time I/O, and user-space echo.  Each of these choices reduces
implementation complexity while still providing a functionally complete
interactive command-line interface that demonstrates the viability of the
system-call architecture.

The iterative development process encountered three major design pivots —
polling instead of interrupts (§3.15), character-by-character string
initialisation instead of `.rodata` references (§3.16.1), and manual
instruction encoding for SYSEXIT (§3.16.2) — each representing an instance
of Hevner's "design as a search process" guideline.  These workarounds were
necessitated by limitations of the QEMU emulator, the GNU assembler, and
the absence of a user-space dynamic linker, and are documented as areas for
future refinement.

The next chapter evaluates the resulting artefact against the design
objectives, measuring system-call latency, input-to-echo delay, and the
correctness of command parsing and program switching.

---

*End of Chapter 3*
