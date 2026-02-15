# Chapter 6 — Conclusion and Future Work

## 6.1  Introduction

This chapter concludes the thesis by revisiting the research objectives
stated in Chapter 1, synthesising the principal findings from the evaluation
(Chapter 5), reflecting on the contributions and limitations of the work,
and outlining concrete directions for future development.  The chapter is
organised as follows: §6.2 summarises the research problem and the approach
taken; §6.3 revisits each of the five research objectives and assesses the
degree to which they have been met; §6.4 distils the key contributions;
§6.5 discusses the lessons learned during the project; §6.6 acknowledges the
limitations of the current implementation; §6.7 presents a structured
roadmap of future work; and §6.8 provides closing remarks.

---

## 6.2  Summary of the Research

The goal of this research was to design, implement, and evaluate an
interactive shell interface for **MobyDick OS**, an experimental x86-64
operating system developed from scratch as a university research project.
The shell was intended to serve as the primary user-facing component of the
system, exercising the full vertical software stack from hardware I/O ports
through kernel system calls to user-space command processing.

The work required solving a set of tightly coupled systems-programming
problems: configuring the Intel SYSENTER/SYSEXIT fast system-call mechanism
in 64-bit long mode, developing a PS/2 keyboard driver capable of
processing Scancode Set 2 with modifier-key tracking and a three-layer
garbage filter, implementing I/O system calls (`read`, `write`, `getchar`)
that bridge the Ring 3 / Ring 0 privilege boundary, building a user-space
shell program with a Read-Eval-Print Loop (REPL), command parsing, built-in
command dispatch, line editing, and command chaining, and providing a
program-switching mechanism via an `exec` system call that replaces the
running task with a new PIE ELF-64 binary.

The implementation was carried out entirely in C and x86-64 assembly,
comprising 2,790 lines of code across 19 source files for the
shell-related subsystem, within a total kernel codebase of 14,479 lines
across 145 files.  All development and testing were performed under the
QEMU emulator with a SandyBridge CPU model, 4 GiB RAM, and serial-console
output.

---

## 6.3  Revisiting the Research Objectives

Chapter 1 (§1.3) defined five research objectives.  Each is revisited below
with a summary of the evidence gathered through design and development (Chapter 3)
and evaluation (Chapter 5).

### 6.3.1  Objective 1 — POSIX-like I/O System Call Interface

> *Design and implement three I/O system calls — `syscall_read()`,
> `syscall_write()`, and `syscall_getchar()` — within the kernel, register
> them in the system call dispatch table, and provide corresponding
> user-space wrappers that invoke SYSENTER with the correct register
> conventions.*

**Assessment: Fully achieved.**

Three I/O system calls were implemented in `kernel/syscall_io.c` and
registered in the dispatch table (`syscall/syscall.c`) as handlers
`SYSCALL_READ` (0x10), `SYSCALL_WRITE` (0x11), and `SYSCALL_GETCHAR`
(0x12).  User-space wrappers were provided in
`user/libc/include/syscall_user.h` using the `DEFINE_SYSCALL` and
`EMIT_SYSENTER_SYSCALL_NAME` macros, which generate inline assembly that
loads the syscall number into `RAX`, arguments into `RDI`/`RSI`/`RDX`, and
invokes `SYSENTER`.  The evaluation (§5.2, test cases F3–F6, F11, F13–F15)
confirmed that all three system calls function correctly for both
single-character and multi-character operations.  The system-call path
analysis (§5.3) verified that the round-trip overhead is approximately
32–42 instructions excluding the handler body.

### 6.3.2  Objective 2 — PS/2 Keyboard Driver

> *Implement a keyboard driver that initialises the 8042 PS/2 controller,
> processes Scancode Set 2 byte sequences through a state machine, manages
> a 256-byte ring buffer, and incorporates a polling-based input mechanism
> with garbage scancode filtering.*

**Assessment: Fully achieved.**

The PS/2 controller initialisation is implemented in `drivers/i8042/i8042.c`
(326 LOC), performing self-test, port testing, device detection, scancode
set configuration, and interrupt enable.  The keyboard driver
(`kernel/keyboard.c`, 235 LOC) implements a state machine that tracks
extended prefixes (`0xE0`), release prefixes (`0xF0`), and modifier-key
state (Left Shift, Right Shift, Left Ctrl), translating make-codes to ASCII
via two 128-entry lookup tables (`scancode_to_ascii[]` and
`scancode_to_ascii_shifted[]`).  A 256-byte ring buffer decouples the
producer (polling loop) from the consumer (system call path).  The
three-layer garbage filter — status-register error-flag checking,
consecutive-duplicate rejection, and invalid-scancode-range rejection —
ensures robust operation under QEMU's polling model.

The evaluation (§5.2.3) confirmed coverage of the full US-QWERTY layout
including all 26 letters, 10 digits, 11 punctuation keys, and functional
keys (Enter, Backspace, Tab, Space).  Test cases F7–F9, F18–F21
exercised modifier keys, special characters, and boundary conditions.
The input-to-echo latency analysis (§5.4) measured a typical end-to-end
delay of 3–6 ms, dominated by the polling detection interval, which is
well below the human perceptual threshold.

### 6.3.3  Objective 3 — Interactive Shell

> *Create a user-space shell program implementing a REPL with prompt
> display, character-by-character input with backspace handling,
> whitespace-based command parsing, semicolon-delimited command chaining,
> and a table-driven dispatch mechanism for built-in commands.*

**Assessment: Fully achieved.**

The shell program (`user/shell/shell.c`, 468 LOC) implements:

- **Prompt display** — the `mobydick>` prompt is printed via `write()` at
  the start of each REPL iteration.
- **Character-by-character input** — `read_line()` calls `getchar()` in a
  loop, echoing each character to the terminal via `write()`.
- **Backspace editing** — the VT100 destructive-backspace sequence
  (`\b \b`) erases the previous character both visually and in the input
  buffer.
- **Command parsing** — `parse_command()` tokenises input on whitespace,
  supporting up to 16 arguments (`MAX_ARGS`).
- **Command chaining** — `shell_loop()` splits input on semicolons and
  dispatches each sub-command sequentially.
- **Table-driven dispatch** — `init_commands()` populates a static array
  of `Command` structures (name, function pointer, help text), and
  `execute_command()` performs a linear search with `strcmp()`.

Four built-in commands are provided: `help`, `echo`, `exec`, and `ls`.
The evaluation (§5.2, 22 test cases) confirmed that all features work
correctly, including edge cases such as empty arguments, maximum argument
count, leading/trailing whitespace, and long input buffers.

### 6.3.4  Objective 4 — Program Switching via Exec

> *Design and implement a program switching mechanism comprising a
> kernel-side `syscall_exec()` function that maps program identifiers to
> embedded ELF binary addresses, and a user-space wrapper providing an
> `exec_program()` inline function.*

**Assessment: Fully achieved.**

The exec system call is registered as `SYSCALL_EXEC` (0x2) in the dispatch
table.  The kernel handler `do_exec()` (`kernel/syscall_exec.c`) maps
integer program identifiers (`PROG_INIT=0`, `PROG_SHELL=1`,
`PROG_TESTIO=2`) to the corresponding binary-blob start addresses embedded
in the kernel image, frees the current task's memory via `task_free()`,
and loads the new program through `exec_user2()` (`kernel/user.c`), which
creates a fresh PML4 page table, identity-maps the user address space,
loads the ELF-64 segments, and transfers control via
`task_switch_and_exec()`.  The user-space wrapper
(`user/libc/include/syscall_user_exec.h`) provides an `exec_program()`
inline function that invokes `SYSENTER` with the appropriate register
conventions.

The evaluation (§5.2, test cases F13–F17) confirmed that program switching
works for all three embedded programs (shell self-reload, testio, init),
that invalid program names produce a graceful error message, and that the
`exec` command with no arguments prints usage information.

### 6.3.5  Objective 5 — Evaluation

> *Assess the shell implementation through functional testing, measurement
> of input latency and system-call performance, comparison with reference
> educational OS shells, and analysis of architectural trade-offs.*

**Assessment: Fully achieved.**

Chapter 5 presented a comprehensive evaluation organised around five
perspectives:

1. **Functional correctness** — a 22-test matrix covering all commands,
   editing features, modifier keys, and edge cases, all passing
   consistently across multiple QEMU sessions (§5.2).
2. **System-call path analysis** — a stage-by-stage trace of the
   SYSENTER/SYSEXIT round trip, measuring 32–42 instructions of kernel
   entry/exit overhead and documenting the two CR3 switches per call
   (§5.3).
3. **Input-to-echo latency** — a component-level breakdown yielding a
   typical latency of 3–6 ms, with the polling detection delay as the
   dominant contributor (§5.4).
4. **Code size and memory footprint** — the shell subsystem comprises
   2,790 LOC (19.3% of the codebase); the running shell consumes
   approximately 6 MiB of physical memory (§5.5).
5. **Comparative assessment** — MobyDick was compared against xv6, MINIX 3,
   Pintos, and OS/161 across 11 feature dimensions, and all 10 design
   objectives were confirmed as achieved (§5.6).

Threats to validity were explicitly discussed (§5.7), including the
emulation-only testing environment, the single-task operating model, the
absence of an automated regression framework, and the limited character-set
coverage.

---

## 6.4  Contributions

Drawing together the findings from the implementation and evaluation
chapters, this research makes the following contributions:

### 6.4.1  A Complete Shell for a From-Scratch x86-64 OS

The primary contribution is a fully functional interactive shell that
integrates six system calls (`read`, `write`, `getchar`, `exec`, `exit`,
`foo`), a PS/2 keyboard driver with Scancode Set 2 support, and a
user-space REPL with command parsing, argument handling, line editing, and
command chaining — all running on a custom operating system that boots via
GRUB2, transitions through 32-bit protected mode to 64-bit long mode, and
executes user programs in hardware-isolated address spaces with separate
page tables.  The shell is compact (468 LOC, ~12–16 KB binary) and
demonstrates that a usable command-line interface can be built atop a
minimal kernel infrastructure of only 11 system calls.

### 6.4.2  SYSENTER/SYSEXIT in 64-bit Long Mode

MobyDick is, to the best of the author's knowledge, the only educational
operating system that implements the SYSENTER/SYSEXIT fast system-call
mechanism in x86-64 long mode.  The implementation required solving the
REX.W encoding problem (the GNU Assembler does not emit the required
`0x48` prefix for 64-bit `SYSEXIT`), designing the `.kernel_umem` shared
code section mapped into both kernel and user address spaces, and
managing the dual CR3 switches on each system-call round trip.  The
resulting overhead of 32–42 instructions compares favourably with
interrupt-based alternatives.

### 6.4.3  Practical QEMU Workarounds

The project documents and provides robust solutions for three QEMU
emulation issues encountered during development:

1. **PS/2 interrupt delivery failure** — IRQ 1 is not delivered because
   `enable_irq()` unmasks the legacy 8259A PIC (already disabled) rather
   than programming the I/O APIC redirection table.  The workaround is a
   polling-based keyboard input model with a three-layer garbage filter
   (§3.15).
2. **Scancode Set 2 requirement** — QEMU delivers Scancode Set 2
   regardless of the configured scancode set, requiring dedicated
   translation tables rather than the Scancode Set 1 assumed by most
   OS-development tutorials (§3.9).
3. **Garbage scancode artefacts** — polling the i8042 data port produces
   spurious bytes (`0x00`, `0xFF`, repeated codes) that must be filtered
   at three levels (§3.9.3).

These workarounds are directly applicable to other QEMU-hosted OS
development projects and constitute practical engineering knowledge not
readily available in existing educational OS documentation.

### 6.4.4  PIE ELF-64 User-Space Binaries

MobyDick is unique among the educational systems surveyed (xv6, MINIX 3,
Pintos, OS/161) in loading user programs as Position-Independent
Executables.  The implementation revealed a subtle interaction between
the PIE ELF loader, linker-script segment definitions, and page-table
mappings that causes string literals in `.rodata` to have incorrect
virtual addresses.  The documented workaround — runtime character-by-
character string initialisation — and its root-cause analysis (§3.16.1)
provide a reference for other projects encountering similar constraints.

### 6.4.5  Program Switching Without Fork

The `SYSCALL_EXEC` mechanism demonstrates a complete task lifecycle — zone
allocation, ELF loading, page-table creation, privilege transition, task
destruction, and reload — without the complexity of the Unix `fork()/exec()`
model.  This provides an accessible intermediate step for understanding
process management: simpler than fork+exec, yet sufficient for interactive
program switching with three embedded programs.

---

## 6.5  Lessons Learned

The development of the MobyDick OS shell interface yielded several lessons
that may be instructive for future educational OS projects:

### 6.5.1  The Emulation Gap

QEMU provides an invaluable development and debugging environment, but its
behaviour diverges from real hardware in ways that are difficult to predict.
The PS/2 interrupt delivery failure (§3.15) consumed significant debugging
effort before the root cause — `enable_irq()` targeting the disabled 8259A
PIC rather than the I/O APIC redirection table — was identified.  The lesson
is that **emulator-specific workarounds should be isolated behind
abstraction boundaries** so that they can be replaced when the underlying
issue is resolved.  In MobyDick, the polling model is cleanly encapsulated
within `keyboard_buffer_getchar()`, making a future transition to
interrupt-driven input a localised change.

### 6.5.2  Minimal Viable System Calls

The shell was brought to full functionality with only six system calls
(three I/O, one exec, one exit, one test).  This confirms the principle —
well established in the microkernel literature (Liedtke 1995, Heiser and
Elphinstone 2016) — that a small, carefully chosen system-call interface
is sufficient for a wide range of user-space functionality.  The design
discipline of starting with the absolute minimum and adding calls only when
a concrete user-space requirement demands them prevented interface bloat and
kept the kernel attack surface small.

### 6.5.3  The Value of Debug Instrumentation

The `SHELL_DEBUG` and `RUN_AUTO_TESTS` compile-time flags proved
indispensable during development.  `SHELL_DEBUG` enabled per-keystroke
byte-level tracing that revealed subtle input-processing errors (trailing
carriage-return characters, off-by-one token boundaries, `strcmp()` failures
due to invisible whitespace).  `RUN_AUTO_TESTS` provided a scripted smoke
test that could be executed on every build without manual intervention.
Investing in debug instrumentation early — even in a research prototype —
pays dividends throughout the project lifecycle.

### 6.5.4  User-Space Echo as a Design Choice

Placing character echo in user space (the shell calls `write()` for each
character received from `getchar()`) rather than in the kernel driver
increases the number of system-call round trips per keystroke from zero to
one but provides the shell with full control over what is displayed.  This
enables features such as suppressing echo for control characters,
implementing the destructive-backspace sequence, and potentially supporting
password input (no-echo mode) in the future.  The additional system-call
cost is negligible given the 32–42 instruction overhead measured in §5.3.

### 6.5.5  Character-by-Character String Initialisation

The PIE `.rodata` constraint (§3.16.1) was the most unexpected technical
obstacle encountered.  The workaround — initialising every string literal
character by character at runtime — is inelegant but effective.  The deeper
lesson is that **position-independent code on bare metal, without a dynamic
linker to process GOT/PLT relocations, requires careful attention to
segment layout and relocation**.  This is a detail that most educational OS
textbooks do not address, because they typically use statically linked,
non-PIE executables.

---

## 6.6  Limitations

The limitations of the current implementation are summarised below.  Each
limitation is a direct consequence of a deliberate scope decision or an
unresolved engineering constraint; none represents a fundamental
architectural barrier.

### 6.6.1  Single-Task Execution Model

MobyDick supports only one user-space task at a time
(`extern task_t *user_task`).  The `exec` command replaces the current task
entirely; there is no concurrent process execution, no `fork()` system call,
and no scheduler-based multitasking.  This limits the shell to a strictly
sequential command-execution model and precludes background jobs, pipelines,
and job control.

### 6.6.2  Polling-Based Keyboard Input

The keyboard driver uses a polling loop with a 50,000-iteration delay
between poll attempts, consuming CPU time while waiting for input.  While
the resulting 3–6 ms echo latency is imperceptible to the user, the
polling model prevents the kernel from performing useful work (or sleeping
to conserve power) between keystrokes.  The root cause — an unprogrammed
I/O APIC redirection entry for IRQ 1 — is understood (§3.15) but has not
yet been fixed.

### 6.6.3  No File System

There is no file system implementation.  User programs are embedded in the
kernel image as binary blobs at build time.  The `read()` system call
supports only `STDIN_FILENO` (fd 0), and `write()` supports only
`STDOUT_FILENO` (fd 1) and `STDERR_FILENO` (fd 2).  The `ls` command
returns a hard-coded list of program names rather than reading a directory.

### 6.6.4  No External Commands

All commands are built-in; there is no mechanism for loading and executing
arbitrary programs from a file system.  The `exec` command can only switch
to one of the three programs compiled into the kernel image (init, shell,
testio).

### 6.6.5  Limited Line Editing

Only backspace is supported.  There is no cursor movement (arrow keys), no
command history (up/down arrows), no tab completion, and no line-editing
capabilities beyond the VT100 destructive-backspace sequence.

### 6.6.6  US-QWERTY Layout Only

The scancode translation tables are hard-coded for the US-QWERTY keyboard
layout.  No mechanism exists for selecting alternative layouts or for
handling multi-byte character encodings (Unicode).

### 6.6.7  Emulation-Only Validation

All testing was performed under QEMU.  The system has not been validated on
bare-metal x86-64 hardware, and the timing characteristics (system-call
latency, poll intervals, echo delay) may differ substantially on real
hardware.

---

## 6.7  Future Work

The following subsections describe concrete directions for future
development, ordered from the most immediately actionable (building directly
on existing infrastructure) to the most architecturally ambitious.

### 6.7.1  Interrupt-Driven Keyboard Input

**Priority: High.  Effort: Low–Medium.**

The most immediate improvement is to replace the polling-based keyboard
model with interrupt-driven input.  The root cause of the current polling
workaround has been identified (§3.15.3): the `enable_irq()` function
unmasks the legacy 8259A PIC instead of programming the I/O APIC
redirection table for IRQ 1.  The fix requires a single call to the
existing `IOAPIC_SET_REDIR_TAB` macro in `include/ioapic.h`:

```c
ioapic_redir_tbl_t redir = {0};
redir.vector   = 0x21;          // Keyboard interrupt vector
redir.delmod   = IOAPIC_FIXED;
redir.destmod  = IOAPIC_PHYSICAL;
redir.mask     = 0;             // Unmask
redir.dest     = 0;             // BSP LAPIC ID
IOAPIC_SET_REDIR_TAB(ioapic_obj, 1, redir);
```

With interrupt-driven input, the keyboard ISR (`keyboard_interrupt_handler`)
would place scancodes in the ring buffer on each IRQ 1, eliminating the
50,000-iteration poll loop.  `keyboard_buffer_getchar()` could then use a
`HLT`-based idle loop, reducing CPU utilisation from approximately 95% to
near zero while waiting for input.  The expected echo latency would drop
from 3–6 ms to well under 1 ms.

The three-layer garbage filter can be retained as a defence-in-depth
measure even after interrupts are enabled, since spurious scancodes could
still occur on certain hardware configurations.

### 6.7.2  Automated Test Harness

**Priority: High.  Effort: Medium.**

The current `RUN_AUTO_TESTS` mode provides basic smoke testing but relies
on manual inspection of serial-console output.  A robust automated test
framework would:

1. **Drive QEMU programmatically** using the QEMU Machine Protocol (QMP)
   or `expect`-style scripting over the serial port.
2. **Inject keystrokes** by writing to the QEMU monitor's `sendkey` command.
3. **Capture serial output** and compare it against expected strings using
   regular expressions.
4. **Report pass/fail verdicts** automatically, enabling integration into
   a continuous-integration pipeline.

This would transform the 22-test matrix documented in §5.2 from a manual
protocol into a fully automated regression suite, greatly reducing the cost
of verifying future changes.

### 6.7.3  Command History

**Priority: Medium.  Effort: Low–Medium.**

A command-history facility would store previously entered commands in a
circular buffer and allow the user to recall them using the Up and Down
arrow keys.  The implementation requires:

1. **Arrow-key scancode handling** — Scancode Set 2 encodes arrow keys with
   the extended prefix `0xE0` followed by `0x75` (Up), `0x72` (Down),
   `0x6B` (Left), and `0x74` (Right).  The keyboard driver already
   processes the `0xE0` prefix; the extended scancode table
   (`scancode_to_ascii_ext[]`) would need entries for these keys,
   mapping them to special escape sequences or sentinel values.

2. **History ring buffer** — a fixed-size circular buffer of command strings
   (e.g., 16 entries of 256 characters each, totalling 4 KiB) maintained
   in user-space memory.

3. **Line replacement in `read_line()`** — when the user presses Up or Down,
   the current input buffer is replaced with the selected history entry,
   and the terminal display is updated by erasing the current line and
   reprinting the recalled command using VT100 escape sequences
   (`\033[2K\r`).

### 6.7.4  Cursor Movement and Advanced Line Editing

**Priority: Medium.  Effort: Medium.**

Extending line editing beyond backspace to include left/right cursor
movement, Home/End, and Delete would significantly improve the user
experience.  This requires:

- Tracking a separate **cursor position** within the input buffer
  (currently, the cursor is always at the end of the input).
- Implementing **insert mode** — inserting a character at the cursor
  position shifts subsequent characters right.
- Using **VT100 escape sequences** (`\033[nD`, `\033[nC`) to move the
  terminal cursor without rewriting the entire line.

A more ambitious extension would implement a `readline`-style library in
user space, providing Emacs-like keybindings (Ctrl+A for beginning of line,
Ctrl+E for end of line, Ctrl+K for kill-to-end, Ctrl+U for kill-to-start).

### 6.7.5  Process Concurrency: Fork and Wait

**Priority: Medium–High.  Effort: High.**

The most architecturally significant extension would be to implement
`fork()` and `wait()` system calls, enabling the shell to spawn child
processes rather than replacing itself.  This would require:

1. **Task duplication** — copying the current task's page tables, ELF
   segments, and stack into a new `task_t` structure allocated from the
   zone allocator.
2. **A task list** — replacing the single `user_task` pointer with a
   linked list or array of tasks, indexed by a process identifier (PID).
3. **A scheduler** — implementing at minimum a round-robin scheduler that
   switches between tasks on a timer interrupt (the APIC timer
   infrastructure already exists in `kernel/apic_timer.c`).
4. **`wait()` semantics** — blocking the parent shell until the child
   process exits, then returning control to the shell prompt.

With fork and wait, the `exec` command would follow the standard Unix
pattern: `fork()` to create a child, `exec()` in the child to load the
new program, and `wait()` in the parent shell to block until the child
completes.  This would allow the shell to survive program execution and
maintain state (e.g., command history, environment variables) across
multiple invocations.

### 6.7.6  Pipe and I/O Redirection

**Priority: Low–Medium.  Effort: High.**

Building on fork/wait, pipes and I/O redirection would enable command
composition:

- **Pipes** (`cmd1 | cmd2`) — creating an anonymous in-kernel buffer
  (pipe) and connecting the `STDOUT` of one process to the `STDIN` of
  the next via file-descriptor manipulation.
- **Output redirection** (`cmd > file`) — requires a minimal file system
  (see §6.7.7) to open a file and redirect `write()` output to it.

The shell parser would need to be extended to recognise the `|`, `>`, `<`,
and `>>` operators and to set up the corresponding file descriptors before
calling `exec()` in the child process.

### 6.7.7  A Minimal File System

**Priority: Medium.  Effort: High.**

A file system would eliminate the need to embed user programs as binary
blobs in the kernel image and would enable the `ls` command to list actual
directory contents rather than a hard-coded program list.  A pragmatic
approach for MobyDick would be to implement a simple RAM-based file system
(ramfs) or a read-only initial RAM disk (initrd):

1. **Ramfs** — a tree of in-memory inodes and data blocks, created at
   boot time from a TAR or CPIO archive embedded in the kernel image.
   This is the approach used by Linux's `rootfs` and `initramfs`.
2. **FAT-12/16 on a virtual disk** — QEMU can attach a virtual floppy or
   hard disk image.  A minimal FAT driver (typically 500–1,000 LOC)
   would enable reading files from a disk image prepared on the host.

Either approach would require implementing `open()`, `close()`, and
`stat()` system calls and extending `read()`/`write()` to support file
descriptors beyond 0, 1, and 2.

### 6.7.8  Dynamic ELF Loading and .rodata Fix

**Priority: Medium.  Effort: Medium.**

The character-by-character string initialisation workaround (§3.16.1) could
be eliminated by implementing a minimal user-space dynamic linker that
processes GOT (Global Offset Table) and PLT (Procedure Linkage Table)
relocations at load time.  Alternatively, the ELF loader (`elf64_load()`)
could be extended to apply static relocations (of type `R_X86_64_RELATIVE`)
found in the `.rela.dyn` section of the PIE binary.  This would allow
string literals and other `.rodata` references to work correctly without
runtime initialisation, reducing the source code size of the shell's
`init_commands()` by approximately two-thirds.

### 6.7.9  4 KiB Page Support

**Priority: Low–Medium.  Effort: Medium.**

MobyDick currently uses 2 MiB huge pages exclusively.  The shell's
effective physical memory footprint is 6 MiB (three 2 MiB pages) despite
the actual code, data, and stack occupying far less.  Adding 4 KiB page
support to the page allocator (`memory/page.c`) and page-table
construction code would reduce the shell's memory footprint by an order of
magnitude — to approximately 20–40 KiB for a typical session — and would
enable more precise memory protection (e.g., separate read-only permission
for `.rodata` and `.text`).

### 6.7.10  Bare-Metal Validation

**Priority: Low.  Effort: Medium–High.**

All results in this thesis were obtained under QEMU emulation.  Validating
the system on bare-metal x86-64 hardware (e.g., an Intel NUC or a legacy
desktop with a PS/2 keyboard port) would:

- Confirm that the SYSENTER/SYSEXIT mechanism works correctly on real
  silicon (including the REX.W encoding).
- Verify the PS/2 interrupt path with a real 8042 controller, potentially
  eliminating the need for the polling workaround entirely.
- Provide realistic timing data for system-call latency, TLB flush cost
  (CR3 switches), and keyboard echo delay.
- Uncover any QEMU-specific assumptions in the memory-mapping or
  device-initialisation code.

### 6.7.11  Multi-User Support and Login Shell

**Priority: Low.  Effort: High.**

In the long term, the shell could be extended to support multiple user
accounts with a login prompt, password authentication, and per-user home
directories.  This would require a file system (§6.7.7), a user-database
mechanism (e.g., a `/etc/passwd` equivalent), and per-process user
identifiers (UIDs) checked by the system-call handlers for access control.

---

## 6.8  Closing Remarks

This thesis has presented the design, implementation, and evaluation of an
interactive shell interface for MobyDick OS, an experimental x86-64
operating system developed from scratch.  The shell — at 468 lines of C
running in user-space Ring 3 — demonstrates that a usable command-line
interface with line editing, command chaining, and program switching can be
constructed atop a minimal kernel of 11 system calls, a polling-based PS/2
keyboard driver, and a SYSENTER/SYSEXIT fast-call mechanism operating in
64-bit long mode.

All five research objectives have been fully achieved.  The 22-case
functional test matrix confirms correctness across all specified features.
The system-call path achieves an entry/exit overhead of 32–42 instructions,
the keypress-to-echo latency is 3–6 ms (an order of magnitude below human
perception), and the entire shell subsystem comprises under 2,800 lines of
code — 19.3% of the total codebase — with a runtime memory footprint of
approximately 6 MiB.

The implementation encountered and resolved several non-trivial engineering
challenges — QEMU PS/2 interrupt delivery failure, REX.W SYSEXIT encoding,
PIE `.rodata` address corruption, and GDT placement below the null-page
trap — each of which is documented in sufficient detail to serve as a
reference for future educational OS projects.  The root cause of the PS/2
interrupt issue has been identified, and a concrete fix using the I/O APIC
redirection table has been specified, providing a clear path to
interrupt-driven keyboard input in a future iteration.

MobyDick OS remains an active research and educational platform.  The
future work outlined in §6.7 charts a progression from immediate
improvements (interrupt-driven input, automated testing) through
intermediate features (command history, cursor movement) to ambitious
extensions (fork/wait, pipes, a file system) that would transform the
system from a single-task demonstration into a multi-process operating
system capable of supporting a full Unix-like shell experience.  Each
stage of this progression builds directly on the infrastructure and
architectural decisions documented in this thesis.

The development of this shell — from the first keystroke read through
a polling loop to the last semicolon-chained command executed across a
SYSENTER privilege transition — has been an exercise in confronting the
fundamental abstractions of systems software in their most concrete form.
It is the author's hope that the resulting system, its documentation, and
the lessons learned will prove useful to others undertaking similar
journeys into the inner workings of operating systems.

---

*End of Chapter 6*
