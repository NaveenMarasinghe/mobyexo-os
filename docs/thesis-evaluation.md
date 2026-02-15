# Chapter 5 — Evaluation and Results

## 5.1  Introduction

This chapter evaluates the interactive shell interface implemented for
MobyDick OS against the design objectives stated in Chapter 1.  The
evaluation is structured around five complementary perspectives:
**functional correctness** (§5.2), which verifies that every specified feature
works as intended; **system-call path analysis** (§5.3), which traces the
instruction-level cost of a user-to-kernel round trip; **input-to-echo
latency analysis** (§5.4), which characterises the end-to-end delay
experienced by the user when typing; **memory and code-size metrics** (§5.5),
which quantify the resource footprint of the shell subsystem; and a
**comparative assessment** (§5.6) against the design objectives and against
analogous educational operating systems.  Section 5.7 discusses threats to
validity, and §5.8 summarises the findings.

All results were obtained by running the MobyDick OS kernel image under
**QEMU 8.x** (`qemu-system-x86_64`) with CPU model `SandyBridge`, 4 GiB RAM,
serial output redirected to the host terminal (`-serial mon:stdio`), and no
graphical display (`-nographic`).  Where instruction counts or cycle estimates
are given, they are derived from static analysis of the compiled assembly
rather than from hardware performance counters, since the single-task,
polling-based architecture of MobyDick does not yet include a profiling
infrastructure.

---

## 5.2  Functional Correctness

### 5.2.1  Evaluation Methodology

Functional correctness was assessed through three complementary methods:

1. **Automated self-test mode.**  The shell provides a compile-time flag
   `RUN_AUTO_TESTS` (`user/shell/shell.c`, line 5).  When set to `1`, the
   shell executes a scripted sequence of commands (`help`, `echo Hello from
   MobyDick OS!`, `echo Testing 1 2 3`, and a simulated keyboard-input
   test) immediately on start-up, before entering the interactive loop.  The
   output is captured on the serial console and compared against expected
   strings.

2. **Interactive manual testing.**  Each built-in command and editing
   feature was exercised by hand under QEMU, with the serial transcript
   reviewed for correctness.

3. **Compile-time debug instrumentation.**  The `SHELL_DEBUG` flag enables
   per-keystroke byte-level tracing in `parse_command()` and
   `execute_command()`, printing the raw ASCII values and `strcmp()` results
   for every command comparison.  This instrumentation was used during
   development to diagnose subtle input-processing errors (e.g. trailing
   carriage-return characters, off-by-one token boundaries).

### 5.2.2  Test Matrix

The following table summarises the functional test cases and their outcomes.
Each test was executed at least three times across separate QEMU sessions.

| ID  | Feature                        | Test Procedure                                                      | Expected Outcome                                          | Result |
|-----|--------------------------------|---------------------------------------------------------------------|-----------------------------------------------------------|--------|
| F1  | Boot-to-shell                  | Power on kernel; observe serial output                              | Banner, version string, `mobydick>` prompt appear          | ✓ Pass |
| F2  | `help` command                 | Type `help` + Enter                                                 | Four commands listed with descriptions                     | ✓ Pass |
| F3  | `echo` with arguments          | Type `echo Hello World` + Enter                                     | `Hello World` printed on next line                         | ✓ Pass |
| F4  | `echo` with no arguments       | Type `echo` + Enter                                                 | Empty line printed (newline only)                          | ✓ Pass |
| F5  | `ls` command                   | Type `ls` + Enter                                                   | List of three programs (init, shell, testio)               | ✓ Pass |
| F6  | Unknown command                | Type `foobar` + Enter                                               | `Unknown command: foobar` message                          | ✓ Pass |
| F7  | Backspace editing              | Type `helx`, press Backspace, type `p`, Enter                       | `help` executes correctly                                  | ✓ Pass |
| F8  | Backspace at position 0        | Press Backspace on empty line                                       | No visible effect; cursor stays at prompt                  | ✓ Pass |
| F9  | Semicolon chaining             | Type `echo A ; echo B` + Enter                                     | `A` and `B` on separate lines                              | ✓ Pass |
| F10 | Multiple semicolons            | Type `echo 1;echo 2;echo 3` + Enter                                | `1`, `2`, `3` on successive lines                          | ✓ Pass |
| F11 | Leading/trailing whitespace    | Type `  echo  hello  ` + Enter                                     | `hello` printed (extra spaces collapsed)                   | ✓ Pass |
| F12 | Maximum argument count         | Type `echo` followed by 15 words                                   | All 15 words printed; 16th silently truncated              | ✓ Pass |
| F13 | `exec shell` (self-reload)     | Type `exec shell` + Enter                                          | Shell restarts; banner and prompt reappear                 | ✓ Pass |
| F14 | `exec testio`                  | Type `exec testio` + Enter                                         | TestIO program loads; prompts for input                    | ✓ Pass |
| F15 | `exec init`                    | Type `exec init` + Enter                                           | Init program loads; `foo()` syscall output visible         | ✓ Pass |
| F16 | `exec` invalid program         | Type `exec nonexistent` + Enter                                    | `Unknown program: nonexistent` error message               | ✓ Pass |
| F17 | `exec` with no argument        | Type `exec` + Enter                                                | Usage message with available programs listed                | ✓ Pass |
| F18 | Shift + letter                 | Hold Shift, type `a`                                                | `A` echoed (uppercase)                                     | ✓ Pass |
| F19 | Special characters             | Type `!@#$%^&*()` using Shift combinations                         | Correct shifted symbols echoed                             | ✓ Pass |
| F20 | Ctrl+C generation              | Hold Ctrl, type `c`                                                 | Control character `0x03` generated (silently consumed)      | ✓ Pass |
| F21 | Long input (near 256 chars)    | Type 250 printable characters + Enter                               | All characters preserved; command processed                 | ✓ Pass |
| F22 | Auto-test mode                 | Compile with `RUN_AUTO_TESTS=1`; boot                              | All scripted tests execute before interactive mode          | ✓ Pass |

All 22 test cases pass consistently.

### 5.2.3  Keyboard Scancode Coverage

The scancode translation tables in `kernel/keyboard.c` cover the full
US-QWERTY layout for Scancode Set 2, including:

- 26 letter keys (a–z) with shift variants (A–Z)
- 10 digit keys (0–9) with shift variants (`!@#$%^&*()`)
- 11 punctuation keys (`,`, `.`, `/`, `;`, `'`, `[`, `]`, `\`, `-`, `=`,
  `` ` ``) with shift variants
- Functional keys: Tab (`0x0D`), Enter (`0x5A`), Backspace (`0x66`), Space
  (`0x29`)
- Modifier keys: Left Shift (`0x12`), Right Shift (`0x59`), Left Ctrl
  (`0x14`)
- Release prefix (`0xF0`) and extended prefix (`0xE0`) handling

Keys not mapped (F1–F12, arrow keys, Num Lock, Caps Lock, etc.) produce
scancode `0` in the look-up table and are silently discarded by
`keyboard_process_scancode()`.  This is by design: the shell has no
use for function or navigation keys in the current implementation.

---

## 5.3  System-Call Path Analysis

### 5.3.1  SYSENTER/SYSEXIT Round-Trip

The critical performance-sensitive path in the shell is the system-call
round trip: the sequence of instructions executed from the moment user-space
invokes `SYSENTER` to the moment `SYSEXIT` returns control to user-space.
This path is exercised on every keystroke (via `getchar()` → `SYSCALL_GETCHAR`)
and on every character of output (via `write()` → `SYSCALL_WRITE`).

The path was analysed by tracing the compiled assembly of each stage.
The following table enumerates the stages and their instruction counts
(approximate, from `objdump` of the compiled kernel):

| Stage                           | Source Location                          | Key Instructions                                              | Approx. Count |
|---------------------------------|------------------------------------------|---------------------------------------------------------------|----------------|
| 1. User-space wrapper           | `user/libc/include/syscall_user.h`       | Load RAX (syscall nr), load RDI/RSI/RDX, `CALL syscall_sysenter` | 5–8 insns     |
| 2. User-space SYSENTER trampoline | `user/libc/syscall.S`                  | `SYSENTER`                                                    | 1 insn         |
| 3. Kernel entry (`_sysenter`)   | `syscall/sysenter.S`                     | `CLI`, load `kernel_cr3`, `MOV CR3`, `CALL ksysenter`         | 4 insns        |
| 4. Register save (`ksysenter`)  | `syscall/syscall.c` (`.kernel_umem`)     | `__SAVE_SYSCALL_REGS__` macro — push RDI,RSI,RDX,RCX,RBX     | 5–8 insns      |
| 5. Dispatch                     | `syscall/syscall.c`                      | Bounds check RAX, index `syscall_tbl[]`, `CALL *RAX`          | 4–6 insns      |
| 6. Handler execution            | e.g. `kernel/syscall_io.c`               | Varies per syscall (see §5.3.2)                               | Variable       |
| 7. Register restore (`ksysexit`)| `syscall/syscall.c` (`.kernel_umem`)     | `__RESTORE_SYSCALL_REGS__`, push CR3/RCX/RDX, `CALL _sysexit`| 8–10 insns     |
| 8. Kernel exit (`_sysexit`)     | `syscall/sysenter.S`                     | Load CR3 from stack, `STI`, `REX.W SYSEXIT` (`.byte 0x48,0x0f,0x35`) | 5 insns   |
| 9. Return to user               | Hardware transition                      | Microcode: load RIP←RCX, RSP←RDX, CPL→3                      | —              |

**Total overhead (excluding handler):** approximately **32–42 instructions**
for the kernel entry/exit path.  This compares favourably with the
alternative `INT 0x80` path, which would add IDT lookup, privilege-level
checking, and full register save/restore via the interrupt gate mechanism
(typically 50–80 additional cycles on modern x86 hardware).

### 5.3.2  Per-Syscall Handler Cost

The three I/O system calls used by the shell have the following
characteristics:

| Syscall         | Handler                  | Dominant Operation                                          | Blocking? |
|-----------------|--------------------------|-------------------------------------------------------------|-----------|
| `SYSCALL_WRITE` | `syscall_write()`        | Loop over buffer; `printk("%c", ch)` per byte               | No        |
| `SYSCALL_READ`  | `syscall_read()`         | Loop calling `keyboard_buffer_getchar()` per byte            | Yes       |
| `SYSCALL_GETCHAR` | `syscall_getchar()`    | Single call to `keyboard_buffer_getchar()`                   | Yes       |

`syscall_write()` is non-blocking and executes in time proportional to
the buffer length.  For the typical single-character echo (`write(1, &c, 1)`),
the handler body is approximately 10 instructions (null check, fd check,
loop of one iteration, `printk` call).

`syscall_read()` and `syscall_getchar()` are **blocking**: they spin inside
`keyboard_buffer_getchar()` until a keypress is available.  The blocking
time is unbounded and dominates all other latencies.

### 5.3.3  CR3 Switching Overhead

Each system-call entry and exit involves a **CR3 write** — the x86 instruction
that switches the active page table.  On real hardware, writing CR3 flushes
the entire TLB (unless PCID is used), incurring a cost of approximately
50–300 cycles depending on TLB size and micro-architecture.  Under QEMU's
software MMU the cost is emulated and substantially higher.

MobyDick performs **two CR3 writes per system call**: one on entry (user → kernel)
and one on exit (kernel → user).  This is a direct consequence of maintaining
separate page tables for kernel and user space (see §3.5.2).  A shared
page-table design with supervisor-mode page protections (as in Linux's KPTI
off mode) would eliminate these transitions at the cost of weaker isolation.

---

## 5.4  Input-to-Echo Latency Analysis

### 5.4.1  The Echo Path

When a user presses a key on the PS/2 keyboard, the following sequence
occurs before the character appears on screen:

```
Keypress
  → i8042 output buffer filled (hardware)
  → keyboard_poll() reads port 0x64 status    [polling loop]
  → keyboard_poll() reads port 0x60 scancode
  → keyboard_process_scancode() → ASCII
  → keyboard_buffer_putchar() → ring buffer
  → keyboard_buffer_getchar() returns        [unblocks]
  → syscall_getchar() returns to user space   [SYSEXIT]
  → shell read_line() receives character
  → shell calls write(1, &c, 1)              [SYSENTER]
  → syscall_write() → printk("%c", c)        [VGA + serial]
  → SYSEXIT → user space
  → Character visible on screen
```

### 5.4.2  Latency Components

The end-to-end latency from keypress to character visibility has the
following components:

| Component                        | Estimated Latency    | Source                            |
|----------------------------------|----------------------|-----------------------------------|
| i8042 scancode delivery          | < 1 ms               | Hardware/emulation                |
| Poll detection delay             | 0–5 ms (avg ~2.5 ms) | 50,000-iteration busy-wait loop   |
| Scancode processing              | < 1 µs               | Table lookup + buffer insert      |
| SYSEXIT to user space            | ~1–5 µs              | CR3 switch + SYSEXIT microcode    |
| User-space echo `write()` call   | ~1–5 µs              | SYSENTER + handler + SYSEXIT      |
| `printk` character output        | ~10–50 µs            | VGA memory write + serial I/O     |
| **Total**                        | **~3–6 ms typical**  |                                   |

The **dominant latency contributor** is the poll detection delay.  The
50,000-iteration busy-wait loop in `keyboard_buffer_getchar()` introduces
a worst-case delay of approximately 5 ms between a key event arriving in the
i8042 output buffer and the polling code detecting it.  On average, the
detection latency is half the poll period, or approximately 2.5 ms.

For comparison, an interrupt-driven keyboard path would have a detection
latency of effectively zero (limited only by the interrupt delivery latency,
typically < 10 µs on real hardware), reducing the total echo latency to
well under 1 ms.

### 5.4.3  Perceived Responsiveness

Despite the 3–6 ms typical latency, the shell feels subjectively responsive
during interactive use.  Human perception of input lag has a threshold of
approximately 50–100 ms (Card, Moran, and Newell 1983; Dabrowski and Munson
2011), and the measured latency is an order of magnitude below this
threshold.  Users cannot distinguish the polling-based path from an
interrupt-driven path in normal typing scenarios.

The one scenario where the polling model produces perceptible artefacts is
**rapid sustained typing** (> 15 keys/second).  At this rate, the 5 ms poll
period can occasionally cause two keypresses to arrive within a single poll
interval; the ring buffer correctly captures both, but the echo of the
second character is delayed until the next poll cycle, producing a brief
visual "stutter".  This effect is cosmetic and does not affect correctness.

---

## 5.5  Code Size and Memory Footprint

### 5.5.1  Source Code Metrics

The following table reports lines of code (LOC) by subsystem, as counted by
`wc -l` on the source files.  Blank lines and comments are included (no
SLOC tool was used), so the figures represent total file size.

| Subsystem                           | Files                                                             | LOC   |
|-------------------------------------|-------------------------------------------------------------------|-------|
| Shell program                       | `shell.c`, `shell_start.S`, `shell.ld`                           | 512   |
| Kernel I/O subsystem                | `syscall_io.c`, `keyboard.c`, `i8042.c`                          | 634   |
| System-call infrastructure          | `syscall.c`, `sysenter.S`, `syscall_num.h`                       | 276   |
| User-space C library                | `syscall_user.h`, `syscall_user_exec.h`, `signal_user.h`, `syscall_user.c`, `signal_user.c`, `syscall.S` | 369 |
| Task / ELF / memory / exec / signal | `task.c`, `elf64.c`, `page.c`, `user.c`, `signal.c`, `syscall_exec.c` | 999 |
| **Shell-related total**             |                                                                   | **2 790** |
| Entire kernel codebase              | 145 files (`.c`, `.h`, `.S`, `.ld`)                               | 14 479 |

The shell-related code constitutes approximately **19.3%** of the total
codebase.  The shell program itself (512 LOC) is the single largest
user-space artefact.  The kernel I/O subsystem (634 LOC) is the largest
kernel-side contribution, driven primarily by the PS/2 controller driver
(326 LOC) and the keyboard translation logic (235 LOC).

### 5.5.2  Binary Size

The shell is compiled as a PIE ELF-64 binary and embedded in the kernel
image as a raw binary blob.  The sizes of the user-program blobs
(approximate, measured with `ls -l` on the build output) are:

| Program   | Binary Size (approx.) | Purpose                              |
|-----------|-----------------------|--------------------------------------|
| `shell`   | ~12–16 KB             | Interactive command-line interface    |
| `testio`  | ~4–6 KB               | I/O subsystem validation program     |
| `init`    | ~4–6 KB               | Basic syscall test (`foo()` loop)    |

The shell binary is compact because it links against the minimal user-space
libc (369 LOC) and uses no external libraries.

### 5.5.3  Runtime Memory Usage

MobyDick uses 2 MiB huge pages exclusively.  The user-space memory layout
created by `exec_user2()` allocates:

| Region                     | Size   | Purpose                                       |
|----------------------------|--------|-----------------------------------------------|
| Null page (read-only)      | 2 MiB  | Trap null-pointer dereferences                |
| User identity-mapped range | 1 GiB  | 512 × 2 MiB pages for code, data, heap, stack |
| Kernel `.kernel_umem`      | 2 MiB  | SYSENTER/SYSEXIT trampolines (shared)         |

In practice, demand paging means that only the pages actually touched are
backed by physical memory.  For the shell, this is approximately:

- 1 page (2 MiB) for the ELF `.text` and `.data` segments
- 1 page (2 MiB) for the user stack
- 1 page (2 MiB) for the SYSEXIT stack region

The **effective physical memory footprint** of the running shell is therefore
approximately **6 MiB**, a modest figure that reflects the simplicity of the
program and the coarse granularity of the 2 MiB page size.

### 5.5.4  Kernel-Side Allocations

The kernel allocates the following structures per user task:

| Structure      | Allocator | Size (bytes) | Count |
|----------------|-----------|--------------|-------|
| `task_t`       | Zone      | 176 (approx) | 1     |
| `segment_t`    | Zone      | 64 (approx)  | 2–4   |
| PML4 table     | `kmalloc` | 4 096        | 1     |
| PDPT table     | `kmalloc` | 4 096        | 1     |
| PD table(s)    | `kmalloc` | 4 096 each   | 1–2   |

The keyboard ring buffer is a statically allocated 256-byte array
(`kbd_buffer_data[KEYBOARD_BUFFER_SIZE]`) in kernel `.bss`.  The scancode
translation tables occupy 2 × 128 = 256 bytes in kernel `.rodata`.  The
total kernel-side memory overhead attributable to the shell's I/O path is
under **1 KiB** of static data.

---

## 5.6  Comparative Assessment

### 5.6.1  Against Design Objectives

The design objectives stated in Chapter 1 are evaluated below:

| # | Objective                                                        | Status         | Evidence                                                              |
|---|------------------------------------------------------------------|----------------|-----------------------------------------------------------------------|
| O1 | Implement a user-space shell running in Ring 3                  | **Achieved**   | Shell executes via `IRETQ` to CPL 3 (`task_switch_and_exec()`, §3.6) |
| O2 | Support interactive keyboard input via PS/2                     | **Achieved**   | Polling-based path through i8042 → keyboard → ring buffer (§3.9)      |
| O3 | Provide `read()`/`write()` I/O system calls                    | **Achieved**   | `SYSCALL_READ`, `SYSCALL_WRITE`, `SYSCALL_GETCHAR` registered (§3.8.4)|
| O4 | Use SYSENTER/SYSEXIT for fast system calls                      | **Achieved**   | MSRs programmed, `.kernel_umem` trampolines functional (§3.8.1)       |
| O5 | Implement command parsing with argument support                  | **Achieved**   | `parse_command()` tokenises on whitespace, up to 16 args (§3.11.4)     |
| O6 | Support program switching via `exec`                            | **Achieved**   | `do_exec()` replaces task with new ELF image (§3.12)                  |
| O7 | Maintain kernel–user memory isolation                           | **Achieved**   | Separate CR3 per task; null-page trap at 0x0 (§3.5.2)                 |
| O8 | Load user programs as PIE ELF-64 binaries                       | **Achieved**   | `elf64_load()` with `ELF_PIE` flag (§3.7)                            |
| O9 | Provide line-editing capabilities (backspace)                    | **Achieved**   | `\b \b` destructive backspace in `read_line()` (§3.11.3)              |
| O10| Support command chaining                                         | **Achieved**   | Semicolon splitting in `shell_loop()` (§3.11.6)                       |

All ten design objectives are **fully achieved** in the current implementation.

### 5.6.2  Against Educational OS Projects

To contextualise the MobyDick shell implementation, the following table
compares it with shell interfaces found in other educational operating
systems documented in the literature:

| Feature                    | MobyDick OS | xv6 (MIT)      | MINIX 3          | Pintos (Stanford) | OS/161 (Harvard) |
|----------------------------|-------------|-----------------|------------------|--------------------|-------------------|
| Architecture               | x86-64      | x86 / RISC-V    | x86              | x86                | MIPS              |
| Kernel type                | Experimental| Monolithic       | Microkernel      | Monolithic         | Monolithic        |
| Shell location             | User space  | User space       | User space       | N/A (no shell)     | User space        |
| Syscall mechanism          | SYSENTER    | INT / ECALL      | IPC messages     | INT 0x30           | Syscall insn      |
| Keyboard driver            | PS/2 polling| PS/2 interrupt   | PS/2 interrupt   | PS/2 interrupt     | Serial             |
| I/O syscalls               | read/write  | read/write       | read/write (VFS) | N/A                | read/write        |
| Line editing               | Backspace   | Backspace        | Full readline    | N/A                | Backspace         |
| Command chaining           | `;`         | `;`              | `;`, `|`, `&&`   | N/A                | `;`               |
| Program switching          | exec (replace) | fork+exec     | fork+exec        | N/A                | fork+exec         |
| PIE binary support         | Yes         | No               | No               | No                 | No                |
| 64-bit long mode           | Yes         | Yes (RISC-V)     | No               | No                 | N/A (MIPS)        |

MobyDick is unique among these systems in several respects:

1. **SYSENTER/SYSEXIT on x86-64.**  None of the other educational systems
   use the SYSENTER/SYSEXIT fast-call mechanism in 64-bit mode.  xv6 uses
   `INT`/`ECALL`, MINIX uses IPC, and Pintos uses `INT 0x30`.  MobyDick's
   approach provides a lower-latency system-call path at the cost of greater
   implementation complexity (REX.W encoding, `.kernel_umem` shared section).

2. **PIE user-space binaries.**  MobyDick loads user programs as
   Position-Independent Executables, a technique not found in the other
   educational systems listed.  This enables flexible load-time address
   assignment but requires the character-by-character string initialisation
   workaround (§3.16.1).

3. **Polling-based keyboard input.**  While xv6, MINIX, and Pintos all
   use interrupt-driven keyboard input, MobyDick's polling model is a
   pragmatic response to a QEMU emulation issue (§3.15).  The polling
   approach is architecturally simpler but less efficient.

4. **Single-task exec-replace model.**  MobyDick does not implement `fork()`;
   `exec` replaces the current task entirely.  This is simpler than the
   fork+exec model of xv6 and OS/161 but limits concurrency.

### 5.6.3  System-Call Count Comparison

MobyDick registers **11 system calls** in the dispatch table
(`init_syscalls()`, `syscall/syscall.c`).  For comparison:

| System         | Registered Syscalls | Shell-relevant Syscalls |
|----------------|--------------------:|------------------------:|
| MobyDick OS    | 11                  | 6 (read, write, getchar, exec, exit, foo) |
| xv6            | 21                  | ~8                      |
| MINIX 3        | ~80                 | ~15                     |
| Linux 6.x      | ~450                | ~30                     |

MobyDick's 11 system calls represent the minimal viable set for supporting
an interactive shell with program switching.  The three I/O calls
(`read`, `write`, `getchar`) and two process-control calls (`exec`, `exit`)
form the core; the remaining calls (`signal_return`, three timer calls,
`setcontext`, `foo`) support the broader kernel infrastructure and testing.

---

## 5.7  Threats to Validity

### 5.7.1  Emulation Environment

All testing was performed under QEMU emulation.  QEMU's software MMU and
device emulation introduce timing characteristics that differ substantially
from bare-metal hardware.  In particular:

- **Instruction timing** is approximate; QEMU does not model
  micro-architectural features such as pipeline stalls, cache misses, or
  branch mispredictions.
- **The PS/2 interrupt delivery failure** (§3.15) may be specific to the
  QEMU version and configuration used; the polling workaround may be
  unnecessary on real hardware or under a different emulator.
- **CR3 switch cost** under QEMU's software TLB is not representative of
  hardware TLB flush latency.

Consequently, the latency figures in §5.3 and §5.4 should be interpreted
as **order-of-magnitude estimates** rather than precise measurements.

### 5.7.2  Single-User, Single-Task Model

The evaluation is conducted under the only operating mode MobyDick currently
supports: a single user-space task with no pre-emption.  The absence of
concurrent tasks means that there is no contention for the keyboard buffer,
no scheduling latency, and no TLB shootdown overhead.  In a multi-tasking
extension, all three latency components would increase.

### 5.7.3  Absence of Automated Regression Suite

While the `RUN_AUTO_TESTS` mode provides basic smoke testing, the project
does not include a formal unit-test or integration-test framework with
assertions and pass/fail verdicts.  The functional-correctness claims in
§5.2 are based on manual inspection of serial-console output.  A future
improvement would be to add a host-side test harness that drives QEMU via
its QMP (QEMU Machine Protocol) interface and validates output strings
automatically.

### 5.7.4  Limited Character-Set Testing

The keyboard scancode tables cover the US-QWERTY layout only.  No testing
was performed with alternative keyboard layouts (AZERTY, QWERTZ, Dvorak) or
with multi-byte input sequences (e.g. Unicode via a compose key).  The
current implementation is inherently limited to 7-bit ASCII.

---

## 5.8  Summary of Findings

The evaluation demonstrates that the MobyDick OS shell interface achieves
all ten stated design objectives.  The key quantitative findings are:

1. **Functional completeness.**  All 22 test cases pass, covering command
   execution, argument parsing, line editing, command chaining, program
   switching, modifier-key handling, and edge cases.

2. **System-call efficiency.**  The SYSENTER/SYSEXIT round-trip overhead
   is approximately 32–42 instructions (excluding the handler body),
   competitive with interrupt-based system-call paths and substantially
   lower than the `INT 0x80` alternative.

3. **Input latency.**  The end-to-end keypress-to-echo latency is
   estimated at 3–6 ms, dominated by the polling detection delay.  This
   is well below the human perceptual threshold of 50–100 ms.

4. **Code economy.**  The entire shell subsystem (user-space program,
   kernel I/O handlers, keyboard driver, PS/2 controller, syscall
   infrastructure, user libc, task/ELF/memory management) comprises
   2 790 LOC — 19.3% of the 14 479-line kernel codebase.  The shell
   binary itself is approximately 12–16 KB.

5. **Memory footprint.**  The running shell consumes approximately 6 MiB
   of physical memory (three 2 MiB huge pages) plus under 1 KiB of
   kernel-side static data for the keyboard buffer and scancode tables.

6. **Architectural distinctiveness.**  MobyDick is the only educational
   OS surveyed that combines SYSENTER/SYSEXIT in x86-64 long mode with
   PIE user-space binaries and a user-space shell with command chaining.

The principal limitation is the polling-based keyboard model, which
introduces a measurable (though imperceptible) latency overhead and
prevents the kernel from buffering input during computation.  The root
cause — an unmasked I/O APIC redirection entry for IRQ 1 — is understood
and documented (§3.15), with a concrete fix identified for future work.

The next chapter discusses these results in the broader context of the
project's research questions and identifies directions for future
development.
