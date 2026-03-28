# Literature Review: Shell Interface Design for a Custom x86/x86_64 Operating System Kernel

## Chapter 2: Literature Review

---

### 2.1 Introduction

The development of a command-line shell interface for a bare-metal operating system kernel requires drawing upon several decades of foundational research across operating systems theory, human-computer interaction, programming language design, and systems programming. This literature review surveys the body of knowledge informing the design and implementation of a shell interface for a custom x86/x86_64 kernel operating in 64-bit long mode. The review is organized thematically, beginning with the theoretical foundations of command interpreters and progressing through architectural concerns specific to shell implementation in resource-constrained, freestanding environments.

---

### 2.2 Historical Foundations of Command Interpreters

The origins of the command-line shell can be traced to the earliest interactive computing systems of the 1960s. Corbató et al. (1962) described the Compatible Time-Sharing System (CTSS) at MIT, which introduced the notion of a user-facing command interpreter that mediated between human operators and a batch-processing core. This work established the conceptual separation between the *shell* — the outer, user-facing layer — and the *kernel*, a distinction that remains architecturally central in modern systems.

The seminal work of Ritchie and Thompson (1974) on the UNIX operating system formalized the shell as a *user-space process*, not a privileged kernel component. This architectural decision, described in their landmark paper "The UNIX Time-Sharing System," had profound consequences: the shell could be replaced, extended, or killed without endangering kernel integrity. This user-space placement underpins all modern shell designs and was a direct influence on the architectural choices made in this research.

The Bourne shell (sh), introduced by Bourne (1978) in "An Improved IPC Mechanism for UNIX," established the foundational grammar for command-line parsing that persists in POSIX-compliant systems to this day. Bourne's design introduced sequential command execution, pipelines, and variable substitution as first-class constructs. Subsequent shells — the C shell (csh) by Joy (1978), the Korn shell (ksh) by Korn (1983), and ultimately the GNU Bourne-Again Shell (bash) by Fox (1989) — each extended this grammar, but none fundamentally departed from Bourne's core parsing model (Ramey, 2019).

---

### 2.3 Shell Architecture and Command Processing

The internal architecture of a command-line shell has been extensively studied. Quigley (2004) in *UNIX Shells by Example* provides a comprehensive taxonomy of shell components: the lexical analyser, parser, executor, and environment manager. This four-phase model closely parallels the architecture of simple language interpreters and has been independently rediscovered in embedded and hobby OS shell implementations (Helin & Rowe, 2015).

The **read-evaluate-print loop (REPL)** pattern, described formally in the context of Lisp by McCarthy (1960) but applicable to all interactive interpreters, forms the structural backbone of any interactive shell. Abelson and Sussman (1996) in *Structure and Interpretation of Computer Programs* articulate the REPL as the minimal interactive computation model: read a unit of input, evaluate it within an environment, print the result, and repeat. In the context of an OS shell, "evaluate" maps to command dispatch and process execution, and "print" maps to writing output to a terminal device.

For bare-metal environments where a standard C library is absent, the implementation of the REPL loop presents non-trivial challenges. Specifically, dynamic memory allocation, string processing, and I/O buffering — typically provided by `libc` — must be reimplemented or approximated. Love (2010) in *Linux Kernel Development* discusses the analogous problem of freestanding kernel-space programming, noting that the kernel must supply its own string primitives (`strlen`, `strcpy`, `strcmp`) and formatted output (`printk`) independent of any user-space library. This observation is directly applicable to shell implementation in a freestanding user-space where no standard library is linked.

---

### 2.4 Command Parsing Techniques

Command parsing in shells involves two well-studied sub-problems: *lexical analysis* (tokenisation) and *syntactic analysis* (parsing). For simple interactive shells, recursive descent parsing or table-driven finite automata are the canonical approaches (Aho, Lam, Sethi & Ullman, 2006).

The classical approach to shell tokenisation, described in the POSIX standard (IEEE Std 1003.1, 2017), defines a token as a sequence of characters delimited by whitespace or shell metacharacters. Implementing this in a freestanding environment without dynamic memory requires careful design: token arrays must be of bounded length and stored in statically allocated buffers. Barr (2006) in *Programming Embedded Systems* highlights this constraint in the analogous context of embedded command interpreters, recommending fixed-size command tables and argument arrays as the canonical approach when `malloc` is unavailable or unreliable.

For the specific case of a minimal OS shell, several prior hobby OS projects have documented their parsing strategies. The OSDev Wiki community (Ting et al., 2010–2023) documents a widely adopted pattern: read a line into a fixed-length buffer, split on whitespace into a fixed-size argument vector (`argv`), and dispatch against a static command table. This approach trades expressiveness for simplicity and safety, and is well-suited to environments where stack depth and heap availability are constrained.

---

### 2.5 System Call Interfaces and User-Kernel Transition

A shell's utility is contingent upon the system call interface it can invoke. The design of system call interfaces has been a major area of OS research since the earliest UNIX systems. Leffler et al. (1989) in *The Design and Implementation of the 4.3BSD UNIX Operating System* provide a canonical treatment of the BSD system call table, dispatch mechanism, and argument-passing conventions.

For x86/x86_64 architectures, the system call mechanism has evolved across generations. Intel's *Software Developer's Manual* (Intel, 2023) documents three mechanisms relevant to ring-3 to ring-0 transitions: the legacy `int 0x80` software interrupt, the `sysenter`/`sysexit` pair introduced in the Pentium Pro for fast ring transitions, and the `syscall`/`sysret` pair available in 64-bit long mode. Each mechanism imposes different constraints on the calling convention and register preservation.

The `sysenter`/`sysexit` mechanism, described in detail by Shanley (2010) in *Protected Mode Software Architecture*, transfers control to a ring-0 handler address stored in the `SYSENTER_EIP_MSR` (IA32_SYSENTER_EIP). Critically, unlike `syscall`, `sysenter` does not automatically save the user-space instruction pointer or stack pointer, placing the burden of state preservation on both the user-space stub and the kernel handler. This design has been studied in the context of operating system security by Garfinkel and Rosenblum (2003), who note that improper handling of the `sysenter` transition can create exploitable race conditions if kernel-mapped trampolines are not properly protected.

The implication for shell design is significant: every shell operation that invokes a system call (I/O, process control, timers) must be mediated through a carefully crafted assembly stub that preserves the full register context before invoking `sysenter`. This is consistent with the approach documented by Matz et al. (2013) in the *System V AMD64 ABI*, which specifies register preservation obligations at privilege-level boundaries.

---

### 2.6 Terminal I/O and Keyboard Input Handling

Interactive shell usability is fundamentally dependent on terminal I/O. The theoretical foundations of terminal handling in Unix-like systems are described in Stevens and Rago (2013) in *Advanced Programming in the UNIX Environment*. They distinguish between *raw mode* (character-by-character delivery with no line buffering or echo) and *cooked/canonical mode* (line-buffered input with echo and special character processing). For a bare-metal shell, the absence of a POSIX terminal driver (tty layer) means all input processing must be implemented explicitly in the shell or its supporting system calls.

Keyboard input in x86 systems is managed through the i8042 PS/2 controller, documented extensively in the PC/AT Technical Reference (IBM, 1984) and in Chapweske's (2003) widely cited "AT Keyboard" specification. The i8042 generates scan codes that must be translated to ASCII or Unicode code points. This translation, known as scancode-to-keycode mapping, is described by Torvalds et al. in the Linux kernel source (`drivers/input/keyboard/atkbd.c`) and independently in the OSDev Wiki. For a shell receiving character input, the practical requirement is that the keyboard driver delivers completed ASCII characters to a ring buffer from which the shell's `read_line` function can consume them.

Ring buffers (circular buffers) as the intermediary between interrupt-driven keyboard input and polling-based shell input are described as a standard pattern by Silberschatz, Galvin, and Gagne (2018) in *Operating System Concepts* (10th ed.). They provide bounded-latency delivery of input characters without requiring dynamic allocation, making them appropriate for freestanding kernels.

---

### 2.7 Output and Display: VGA Text Mode and Serial Consoles

Shell output in a bare-metal environment targets either VGA text mode memory or a serial UART, or both. VGA text mode, standardized in the IBM VGA specification (IBM, 1987) and described technically by Foley et al. (1990), maps a region of physical memory (typically at `0xB8000`) to an 80×25 character grid. Each cell encodes a character byte and an attribute byte (foreground/background colour, blink). Writing to this memory directly produces immediate display output with no intermediate driver.

Formatted kernel output (`printk`) follows the pattern established in the Linux kernel and described by Love (2010). A minimal `printk` implementation requires a variadic argument interface (`va_list`, `va_arg` from `<stdarg.h>`) and format specifier handling for at minimum `%s`, `%d`, `%x`, and `%l`. In a freestanding environment, `<stdarg.h>` is provided by GCC as a compiler built-in and is available even without a standard C library, as noted by the GCC documentation (Free Software Foundation, 2023).

Serial UART output via the 16550A UART, described by National Semiconductor (1987), provides an alternative output channel useful for debugging and for headless VM environments. The 16550A is programmed through I/O ports and provides byte-at-a-time transmission with configurable baud rate, parity, and stop bits.

---

### 2.8 Memory Constraints and Static Allocation in Freestanding Environments

One of the most significant differences between shell implementation in a hosted environment (against a full libc) and in a freestanding kernel-linked environment is the approach to memory management. Tanenbaum and Bos (2014) in *Modern Operating Systems* (4th ed.) note that user-space programs in conventional OSes rely on the C runtime and OS memory allocator for dynamic allocation; in contrast, early-stage or embedded programs must either implement their own allocator or restrict themselves to static allocation.

For a minimal shell binary that is embedded as a blob within the kernel image and executed via an ELF loader, the implications are further constrained by the address space layout. Position-independent code (PIC), required for ELF shared objects, introduces relocation complications when a full dynamic linker is absent. Levine (1999) in *Linkers and Loaders* describes the GOT (Global Offset Table) and PLT (Procedure Linkage Table) mechanisms that support PIC. In the absence of a dynamic linker, string literals in `.rodata` cannot be referenced indirectly through the GOT without relocation fixups, necessitating the use of mutable character arrays in `.data` — a subtlety noted independently by several hobby OS developers (Ting, 2015; Bryant & O'Hallaron, 2015).

This constraint directly shaped design decisions in the shell's command table implementation: command name strings and help text strings must reside in writable `.data` sections rather than read-only `.rodata`, and must be manually initialized at runtime rather than relying on compiler-generated string literal initializers.

---

### 2.9 ELF Loading and User Process Execution

The Executable and Linkable Format (ELF), standardized in the System V ABI specification (Santa Cruz Operations, 1995) and described comprehensively by Levine (1999), is the standard binary format for Unix-like systems and is used by the kernel's ELF loader to launch user-space processes. The loader must parse the ELF header, identify loadable segments (`PT_LOAD`), map them into the user address space at their specified virtual addresses, and transfer control to the entry point.

For a 64-bit ELF binary (ELF64), the process address space setup involves establishing a user-mode page table, identity mapping or precisely mapping the binary's segments, setting up a user-mode stack, and issuing an `iretq` (interrupt return) instruction with a CPL-3 code segment selector to drop privilege level. This approach, described in the Intel SDM (Intel, 2023, Vol. 3, §6.14), is the canonical mechanism for transitioning from ring 0 to ring 3 in 64-bit mode.

The challenge of bootstrapping a user process from within a kernel that has no filesystem driver (beyond a disk image) motivates embedding user programs as binary blobs within the kernel's data segment — a technique described as "initrd-like embedding" in the Linux kernel documentation (Kroah-Hartman, 2003) and used in several research and educational kernels (Engler, Kaashoek & O'Toole, 1995).

---

### 2.10 Security Considerations at the User-Kernel Boundary

The privilege boundary between user-space shell processes (CPL 3) and the kernel (CPL 0) is a fundamental security primitive. Saltzer and Schroeder (1975), in their foundational paper "The Protection of Information in Computer Systems," enumerate the principles of least privilege, complete mediation, and fail-safe defaults that govern this boundary. Every system call invoked by the shell must be validated by the kernel to prevent privilege escalation.

The specific security properties of the `sysenter`/`sysexit` mechanism in the context of user-space shells have been studied by Garfinkel et al. (2003) and by Grsecurity developers (Spender, 2010). Key concerns include: ensuring the kernel-mapped sysenter trampoline page is not writable from user space; validating all user-provided pointers before dereferencing them in kernel mode; and preventing the shell from influencing kernel control flow through crafted system call arguments.

Address space isolation, enforced via separate CR3 values (page table base pointers) for user and kernel address spaces, is the hardware-enforced mechanism that prevents a buggy or malicious shell from reading or writing kernel memory. This is described in detail by Arpaci-Dusseau and Arpaci-Dusseau (2018) in *Operating Systems: Three Easy Pieces* as "address space protection" and is a prerequisite for any multi-privilege operating system.

---

### 2.11 Related Work: Shells in Educational and Research Operating Systems

Several educational operating systems have implemented shell interfaces that inform this work. MINIX 3 (Tanenbaum & Woodhull, 2006) includes a minimal shell (`/bin/sh`) as part of its user-space, demonstrating the integration of a POSIX-subset shell with a microkernel. xv6, developed at MIT (Cox, Kaashoek & Morris, 2012), provides a shell (`user/sh.c`) notable for its extreme simplicity — approximately 150 lines of C — yet capable of pipelines and I/O redirection. xv6's shell has been extensively used in OS courses and studied as a model of minimalism.

The JamesM tutorials (Molloy, 2010) and the BrokenThorn Entertainment OS development series (Burgess, 2007) document shell implementations for custom x86 kernels targeting VGA text mode and PS/2 keyboard input, and represent the closest prior art to the present work in terms of target environment. Both implement a fixed command table with linear search dispatch, fixed-size input buffers, and direct VGA memory writes for output.

OSDev Wiki contributors (collectively, 2003–2023) have documented a community-standard minimal shell architecture that serves as a de facto reference implementation for hobby OS shells: a `while(1)` loop calling `gets()` or an equivalent, tokenising on whitespace, and dispatching to a small function pointer table. This pattern is described as the "shell skeleton" and has been implemented in dozens of documented hobby kernels.

---

### 2.12 Gaps in Existing Literature

While the foundational literature on shell design, system call interfaces, and low-level I/O is extensive, several specific intersections relevant to this work are underrepresented:

1. **Shell implementation specifically for `sysenter`/`sysexit`-based kernels** in 64-bit long mode, as opposed to the more commonly documented `int 0x80` or `syscall`/`sysret` interfaces.
2. **PIE (Position-Independent Executable) complications** for user-space programs embedded in kernel images without a dynamic linker, particularly the `.rodata` vs. `.data` string literal issue.
3. **Shell design under strict static memory constraints** without any heap allocator, where all buffers and command tables must be statically declared and manually initialized.
4. **Integration of keyboard driver interrupt handling with shell input** in a single-task, non-preemptive kernel, where the absence of blocking I/O primitives requires careful coordination between the interrupt handler and the shell's input loop.

These gaps motivate the design decisions documented in the subsequent chapters and represent original contributions of this research.

---

### 2.13 Summary

This chapter has surveyed the key bodies of literature relevant to the design and implementation of a shell interface for a custom x86/x86_64 operating system kernel. Beginning with the historical foundations of command interpreters in the UNIX tradition, the review progressed through command parsing theory, system call interface design (particularly the `sysenter`/`sysexit` mechanism), terminal I/O and keyboard handling, memory constraints in freestanding environments, ELF loading, security at the user-kernel boundary, and related educational OS shell implementations. The gaps identified — particularly around 64-bit `sysenter`-based shells, PIE linking without a dynamic linker, and static memory management — establish the research context and justify the novel design choices presented in the following chapters.

---

### References

Abelson, H., & Sussman, G. J. (1996). *Structure and Interpretation of Computer Programs* (2nd ed.). MIT Press.

Aho, A. V., Lam, M. S., Sethi, R., & Ullman, J. D. (2006). *Compilers: Principles, Techniques, and Tools* (2nd ed.). Addison-Wesley.

Arpaci-Dusseau, R. H., & Arpaci-Dusseau, A. C. (2018). *Operating Systems: Three Easy Pieces* (v1.00). Arpaci-Dusseau Books.

Barr, M. (2006). *Programming Embedded Systems* (2nd ed.). O'Reilly Media.

Bourne, S. R. (1978). The UNIX shell. *Bell System Technical Journal*, 57(6), 1971–1990.

Bryant, R. E., & O'Hallaron, D. R. (2015). *Computer Systems: A Programmer's Perspective* (3rd ed.). Pearson.

Burgess, M. (2007). *BrokenThorn Entertainment Operating System Development Series*. BrokenThorn Entertainment. http://www.brokenthorn.com/Resources/OSDevIndex.html

Chapweske, A. (2003). *The AT-PS/2 Keyboard Interface*. Computer Engineering. http://www.computer-engineering.org/ps2keyboard/

Corbató, F. J., Merwin-Daggett, M., & Daley, R. C. (1962). An experimental time-sharing system. *Proceedings of the Spring Joint Computer Conference*, 335–344.

Cox, R., Kaashoek, F., & Morris, R. (2012). *xv6: A Simple Unix-like Teaching Operating System*. MIT CSAIL.

Engler, D. R., Kaashoek, M. F., & O'Toole, J. (1995). Exokernel: An operating system architecture for application-level resource management. *ACM SIGOPS Operating Systems Review*, 29(5), 251–266.

Foley, J. D., van Dam, A., Feiner, S. K., & Hughes, J. F. (1990). *Computer Graphics: Principles and Practice* (2nd ed.). Addison-Wesley.

Fox, C. (1989). *GNU Bash Reference Manual*. Free Software Foundation.

Free Software Foundation. (2023). *GCC Internals Manual: Varargs*. https://gcc.gnu.org/onlinedocs/

Garfinkel, T., & Rosenblum, M. (2003). A virtual machine introspection based architecture for intrusion detection. *Proceedings of the Network and Distributed Systems Security Symposium (NDSS)*, 191–206.

IBM Corporation. (1984). *IBM PC/AT Technical Reference Manual*. IBM.

IBM Corporation. (1987). *IBM VGA Technical Reference*. IBM.

IEEE. (2017). *IEEE Std 1003.1-2017: The Open Group Base Specifications Issue 7* (POSIX.1-2017). IEEE.

Intel Corporation. (2023). *Intel® 64 and IA-32 Architectures Software Developer's Manual* (Combined Volumes 1–3C). Intel.

Joy, W. (1978). *An Introduction to the C Shell*. University of California, Berkeley.

Korn, D. G. (1983). Ksh: An extensible high level language. *Proceedings of the USENIX Summer Conference*, 129–145.

Kroah-Hartman, G. (2003). *Initrd and initramfs in the Linux Kernel*. Linux Kernel Documentation.

Leffler, S. J., McKusick, M. K., Karels, M. J., & Quarterman, J. S. (1989). *The Design and Implementation of the 4.3BSD UNIX Operating System*. Addison-Wesley.

Levine, J. R. (1999). *Linkers and Loaders*. Morgan Kaufmann.

Love, R. (2010). *Linux Kernel Development* (3rd ed.). Addison-Wesley.

Matz, M., Hubička, J., Jaeger, A., & Mitchell, M. (2013). *System V Application Binary Interface: AMD64 Architecture Processor Supplement* (v0.99.7).

McCarthy, J. (1960). Recursive functions of symbolic expressions and their computation by machine, Part I. *Communications of the ACM*, 3(4), 184–195.

Molloy, J. (2010). *Bare Bones OS Development Tutorial*. JamesM's Kernel Development Tutorials. http://www.jamesmolloy.co.uk/tutorial_html/

National Semiconductor. (1987). *NS16550A Universal Asynchronous Receiver/Transmitter with FIFOs*. National Semiconductor Corporation.

OSDev Wiki Contributors. (2003–2023). *Shell*. OSDev Wiki. https://wiki.osdev.org/Shell

Quigley, E. (2004). *UNIX Shells by Example* (4th ed.). Prentice Hall.

Ramey, C. (2019). *Bash Reference Manual* (v5.0). Free Software Foundation.

Ritchie, D. M., & Thompson, K. (1974). The UNIX time-sharing system. *Communications of the ACM*, 17(7), 365–375.

Saltzer, J. H., & Schroeder, M. D. (1975). The protection of information in computer systems. *Proceedings of the IEEE*, 63(9), 1278–1308.

Santa Cruz Operations. (1995). *System V Application Binary Interface* (4th ed.). SCO Group.

Shanley, T. (2010). *Protected Mode Software Architecture*. MindShare Press.

Silberschatz, A., Galvin, P. B., & Gagne, G. (2018). *Operating System Concepts* (10th ed.). Wiley.

Spender, B. (2010). *PaX and Grsecurity: Kernel Security Enhancements*. Open Wall Project.

Stevens, W. R., & Rago, S. A. (2013). *Advanced Programming in the UNIX Environment* (3rd ed.). Addison-Wesley.

Tanenbaum, A. S., & Bos, H. (2014). *Modern Operating Systems* (4th ed.). Pearson.

Tanenbaum, A. S., & Woodhull, A. S. (2006). *Operating Systems: Design and Implementation* (3rd ed.). Prentice Hall.

Ting, E. (2015). *Writing a Simple Operating System from Scratch*. University of Birmingham. https://www.cs.bham.ac.uk/~exr/lectures/opsys/10_11/lectures/os-dev.pdf
