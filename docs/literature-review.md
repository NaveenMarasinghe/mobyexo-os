# Chapter 2: Literature Review

## 2.1 Introduction

This chapter presents a comprehensive review of existing literature relevant to the development of shell interfaces in microkernel-based operating systems. The review is organized into five main sections: microkernel architectures, shell interface design, system call mechanisms, process management in microkernels, and security considerations. This foundation provides the theoretical and practical basis for developing an efficient shell interface for the MobyDick OS research project.

## 2.2 Microkernel Architecture

### 2.2.1 Fundamental Concepts

Microkernel architecture represents a minimalist approach to operating system design, where only the most essential services run in kernel mode (Liedtke, 1995). Unlike monolithic kernels, microkernels typically implement only basic primitives such as inter-process communication (IPC), basic scheduling, and memory management in the kernel space, while moving traditional kernel services like device drivers, file systems, and network stacks to user space (Tanenbaum & Woodhull, 2006).

The primary advantages of microkernel architecture include:
- **Enhanced modularity**: Services can be added, removed, or updated without kernel modifications
- **Improved reliability**: Faults in user-space services don't crash the entire system
- **Better security**: Reduced trusted computing base (TCB) minimizes attack surface
- **Easier debugging**: User-space services can be debugged with standard tools

### 2.2.2 Historical Development

The microkernel concept emerged in the 1970s with systems like Hydra (Wulf et al., 1974) and gained prominence with Mach in the 1980s (Accetta et al., 1986). Mach demonstrated that a microkernel could support multiple operating system personalities simultaneously, influencing later systems like NeXTSTEP and macOS.

Early microkernels faced performance challenges due to excessive context switching and IPC overhead (Chen & Bershad, 1993). This led to the development of second-generation microkernels like L4, which demonstrated that microkernel-based systems could achieve performance comparable to monolithic kernels through careful design (Liedtke, 1995; Härtig et al., 1997).

### 2.2.3 Modern Microkernel Systems

Contemporary microkernel systems include:

**L4 Family**: The L4 microkernel and its variants (seL4, Fiasco.OC, L4Ka::Pistachio) represent highly optimized implementations focusing on minimal kernel size and maximum performance (Klein et al., 2009). seL4 is notably the first formally verified operating system kernel, providing mathematical proof of functional correctness (Klein et al., 2014).

**MINIX 3**: Developed by Tanenbaum et al. (2006), MINIX 3 emphasizes reliability and self-healing capabilities. Its design places device drivers and system services in isolated user-space processes with automatic restart mechanisms for fault recovery.

**QNX Neutrino**: A commercial real-time microkernel used in embedded systems and automotive applications, demonstrating that microkernels can meet strict real-time requirements (Hildebrand, 1992).

**Zircon**: The microkernel underlying Google's Fuchsia OS, representing a modern approach to microkernel design for general-purpose computing (Google, 2016).

## 2.3 Shell Interface Design

### 2.3.1 Historical Evolution of Shell Interfaces

Shell interfaces have evolved significantly since the early days of computing. The Thompson shell (1971) introduced the concept of a command-line interpreter with pipes and I/O redirection (Ritchie & Thompson, 1974). The Bourne shell (1979) added scripting capabilities and control structures, while the C shell introduced history mechanisms and job control (Joy, 1980).

Modern shells like Bash (Bourne Again Shell) and Zsh combine features from earlier shells with advanced interactive features such as command completion, history searching, and programmable prompt customization (Ramey & Fox, 2020).

### 2.3.2 Shell Architecture Components

A shell interface typically consists of several interconnected components:

**Command Parser**: Responsible for lexical analysis and syntax parsing of user input. Modern parsers implement recursive descent or table-driven parsing algorithms to handle complex command syntax (Aho et al., 2006).

**Command Executor**: Interfaces with the operating system to create processes and manage their execution. This component handles process creation, argument passing, and environment variable management.

**I/O Redirection Handler**: Manages standard input, output, and error streams, implementing redirection operators and pipe mechanisms (Bach, 1986).

**Job Control System**: Manages background and foreground processes, signal handling, and process group management (Stevens & Rago, 2013).

**Built-in Command Processor**: Implements commands that must execute within the shell process itself (e.g., `cd`, `export`, `exit`) rather than spawning external processes.

### 2.3.3 User Interface Design Principles

Research in human-computer interaction has identified key principles for effective shell design:

**Consistency**: Commands should follow predictable patterns and conventions (Norman, 2013). The UNIX philosophy of simple, composable tools exemplifies this principle (Raymond, 2003).

**Feedback**: Users require immediate and clear feedback about command execution, errors, and system state (Nielsen, 1994).

**Error Handling**: Effective error messages should be specific, constructive, and actionable (Shneiderman et al., 2016).

**Discoverability**: While power users benefit from terse commands, systems should provide mechanisms for users to discover available commands and their usage (Cooper et al., 2014).

## 2.4 System Call Interface and Implementation

### 2.4.1 System Call Mechanisms

System calls provide the interface between user-space applications and kernel services. In microkernel systems, this interface is particularly critical as it defines the boundary between trusted kernel code and untrusted user code (Silberschatz et al., 2018).

Traditional approaches include:

**Software Interrupts**: x86 systems historically used `int 0x80` instruction to trigger system calls, causing a transition from user mode to kernel mode (Intel, 2021).

**Fast System Calls**: Modern processors provide optimized instructions like `sysenter`/`sysexit` (Intel) and `syscall`/`sysret` (AMD) that reduce system call overhead by avoiding full interrupt handling (Mandt, 2008).

**Virtual Dynamic Shared Objects (vDSO)**: Linux introduced vDSO to allow certain system calls to execute entirely in user space without kernel transitions, significantly improving performance for frequently-called operations like `gettimeofday()` (Drysdale, 2014).

### 2.4.2 System Call Design in Microkernels

Microkernel systems face unique challenges in system call design:

**Two-Level System Call Model**: Many microkernel systems implement a two-level approach where applications make calls to user-space servers, which in turn invoke kernel primitives (Liedtke, 1996). This adds latency but improves modularity.

**Capability-Based Security**: Systems like seL4 use capabilities for all system calls, ensuring that access control is enforced at every kernel entry point (Klein et al., 2009).

**IPC-Based System Calls**: In pure microkernel designs, most "system calls" are actually IPC messages to system servers. This requires efficient IPC mechanisms to maintain performance (Liedtke, 1993).

### 2.4.3 Essential System Calls for Shell Operation

Shell interfaces require a core set of system calls:

**Process Management**: `fork()`, `exec()`, `wait()`, `exit()` for process creation and lifecycle management (Ritchie & Thompson, 1974).

**File Operations**: `open()`, `close()`, `read()`, `write()` for file I/O and device access (Bach, 1986).

**I/O Control**: `ioctl()` or equivalent for device-specific operations and terminal control (Stevens, 1992).

**Signal Handling**: Mechanisms for asynchronous event notification and process control (Goodheart & Cox, 1994).

## 2.5 Process Management in Microkernel Systems

### 2.5.1 Process Creation Models

Different operating systems implement process creation differently:

**Fork-Exec Model**: UNIX systems traditionally use separate `fork()` and `exec()` calls, where `fork()` creates a copy of the parent process, and `exec()` replaces it with a new program (Ritchie & Thompson, 1974). While elegant, this model can be inefficient in microkernels due to unnecessary copying.

**Spawn Model**: Windows and some microkernel systems use a single `spawn()` operation that creates a new process directly without copying the parent (Russinovich et al., 2017). This approach better suits microkernel architectures.

**Virtual Fork**: Some systems implement copy-on-write mechanisms to make fork more efficient (McKusick & Neville-Neil, 2014).

### 2.5.2 Address Space Management

Microkernel systems typically implement address spaces as first-class kernel objects:

**Capability-Based Addressing**: Address spaces are accessed through capabilities, providing fine-grained access control (Levy, 1984).

**Memory Mapping**: Systems support mapping memory regions between address spaces for efficient data sharing (Appavoo et al., 2003).

**Page-Level Protection**: Hardware page protection mechanisms enforce isolation between processes (Herder et al., 2006).

### 2.5.3 Scheduling Considerations

Shell responsiveness depends on effective scheduling:

**Interactive Process Priority**: Shells and interactive programs typically receive higher priority to ensure responsive user experience (Love, 2010).

**Real-Time Scheduling**: Some microkernel systems provide real-time scheduling guarantees for critical processes (Yodaiken, 1999).

**Multi-Core Scheduling**: Modern systems must efficiently schedule across multiple CPU cores (Lozi et al., 2016).

## 2.6 Input/Output Architecture

### 2.6.1 Terminal I/O Management

Terminal handling in operating systems involves multiple layers:

**Line Discipline**: UNIX systems implement line discipline as an abstraction layer between raw device input and application-level I/O, handling line editing, echo, and special character processing (Stevens & Rago, 2013).

**Terminal Modes**: Systems typically support canonical (line-buffered) and non-canonical (raw) modes, allowing applications to choose appropriate input processing (Rochkind, 2004).

**Terminal Control**: POSIX defines terminal control through the `termios` interface, providing portable access to terminal features (IEEE, 2018).

### 2.6.2 Device Drivers in Microkernel Architecture

Unlike monolithic kernels, microkernels run device drivers in user space:

**Driver Isolation**: User-space drivers cannot corrupt kernel memory, improving reliability (Herder et al., 2009).

**Driver Communication**: Drivers communicate with applications through IPC and with hardware through controlled kernel interfaces (Leslie et al., 1996).

**Interrupt Handling**: Microkernels typically convert hardware interrupts to IPC messages for user-space driver processing (Hohmuth et al., 2004).

### 2.6.3 Buffering and Flow Control

Efficient I/O requires careful buffer management:

**Kernel Buffers**: Data moves through kernel buffers to decouple producer and consumer speeds (Bach, 1986).

**Zero-Copy I/O**: Advanced systems implement zero-copy techniques to minimize data copying overhead (Pai et al., 2000).

**Flow Control**: Terminal systems implement flow control (XON/XOFF or hardware) to prevent data loss (Tanenbaum & Wetherall, 2011).

## 2.7 Security and Isolation

### 2.7.1 Privilege Separation

Microkernel architecture inherently supports the principle of least privilege:

**Minimized TCB**: By moving services to user space, the trusted computing base is reduced, limiting the code that must be verified for security (Shapiro et al., 1999).

**Compartmentalization**: Each service runs in isolated address spaces with only necessary privileges (Provos et al., 2003).

**Capability-Based Security**: Unforgeable capabilities provide fine-grained access control without ambient authority (Hardy, 1985).

### 2.7.2 Shell Security Considerations

Shells present unique security challenges:

**Command Injection**: Shells must sanitize input to prevent command injection attacks (Wheeler, 2015).

**Environment Variable Security**: Environment variables can affect program behavior and must be managed carefully (Chen et al., 2002).

**Path Security**: Command search paths (PATH) can be exploited if not properly controlled (Bishop, 2003).

**Privilege Escalation**: Set-UID programs executed by shells require careful handling to prevent privilege escalation (Tsai et al., 2014).

### 2.7.3 Formal Verification

Recent advances in formal verification have been applied to microkernel systems:

**seL4 Verification**: Klein et al. (2014) demonstrated complete functional verification of the seL4 microkernel, proving that the implementation correctly follows its specification.

**Security Proofs**: Formal methods can prove security properties like information flow control (Murray et al., 2013).

**Verified System Components**: Research extends verification beyond the kernel to system components and applications (Klein et al., 2018).

## 2.8 Performance Optimization

### 2.8.1 IPC Performance

IPC performance is critical in microkernel systems:

**L4 Optimizations**: Liedtke (1993) demonstrated that careful implementation can achieve IPC latencies under 1 microsecond on contemporary hardware.

**Asynchronous IPC**: Asynchronous message passing can reduce blocking and improve throughput (von Behren et al., 2003).

**Shared Memory**: Bulk data transfer often uses shared memory to avoid message copying overhead (Bershad et al., 1990).

### 2.8.2 Context Switching

Frequent context switches impact shell responsiveness:

**Hardware Support**: Modern processors provide features like tagged TLBs to reduce context switch costs (Uhlig et al., 2005).

**Thread Migration**: Careful thread migration across cores affects performance (Li et al., 2007).

**Cache Effects**: Context switches cause cache pollution; optimization strategies minimize this impact (Lozi et al., 2016).

### 2.8.3 Shell-Specific Optimizations

**Command Caching**: Caching command locations reduces repeated PATH searches (Ramey & Fox, 2020).

**Built-in Commands**: Implementing frequently-used commands as built-ins eliminates process creation overhead.

**Background Execution**: Async command execution improves perceived responsiveness (Pike & Kernighan, 1984).

## 2.9 Testing and Debugging

### 2.9.1 Testing Methodologies

Operating system testing requires specialized approaches:

**Unit Testing**: Individual components can be tested in isolation, particularly in microkernel systems where services run in user space (Herder et al., 2006).

**Integration Testing**: Testing interactions between components reveals interface issues (Ammann & Offutt, 2016).

**Stress Testing**: System behavior under heavy load reveals race conditions and resource exhaustion issues (Beizer, 1995).

**Fuzzing**: Automated input generation discovers unexpected failure modes and security vulnerabilities (Zalewski, 2014).

### 2.9.2 Debugging Techniques

**Kernel Debugging**: QEMU and other emulators provide GDB integration for kernel-level debugging (Bellard, 2005).

**User-Space Debugging**: Microkernel systems allow standard debugging tools for user-space services (Rosenberg, 1996).

**Tracing and Logging**: Systematic logging and tracing reveal system behavior and performance characteristics (Cantrill et al., 2004).

## 2.10 Related Research Projects

### 2.10.1 Academic Operating Systems

**MINIX**: Developed as an educational OS, MINIX demonstrates microkernel principles and has influenced numerous research projects (Tanenbaum & Woodhull, 2006).

**xv6**: MIT's teaching OS provides a simple, readable implementation of UNIX concepts, valuable for understanding fundamental operating system mechanisms (Cox et al., 2017).

**Barrelfish**: A research OS exploring multikernel architecture where each core runs a separate kernel instance (Baumann et al., 2009).

### 2.10.2 Shell Research

**Plan 9 rc shell**: Presents a simpler, cleaner shell language design addressing some limitations of POSIX shells (Duff, 1990).

**PowerShell**: Microsoft's object-based shell demonstrates alternatives to text-stream processing (Oakley, 2006).

**Fish**: Focuses on user-friendliness with features like syntax highlighting and autosuggestions (Hogsberg, 2005).

## 2.11 Research Gaps and Opportunities

The literature review reveals several gaps and opportunities:

1. **Simplified Shell Design for Microkernels**: Most shell research focuses on monolithic systems; optimized shell designs for microkernel architectures remain underexplored.

2. **Formal Verification of Shells**: While kernel verification has advanced significantly, shell implementations lack formal verification despite their security importance.

3. **Educational Operating Systems**: Few modern educational OS projects demonstrate complete shell implementation in microkernel architectures.

4. **Performance Characterization**: Limited research exists on shell performance characteristics in microkernel environments.

5. **User Experience**: Shell usability in educational contexts deserves more attention.

## 2.12 Summary

This literature review has examined the theoretical and practical foundations relevant to developing a shell interface for a microkernel-based operating system. Key findings include:

- Microkernel architecture provides superior modularity, reliability, and security compared to monolithic designs, though requiring careful attention to IPC performance
- Shell interface design has evolved significantly, with established principles for effective command-line interaction
- System call mechanisms in microkernels differ fundamentally from monolithic systems, often involving two-level architectures
- Process management models vary, with the traditional fork-exec model being suboptimal for microkernel systems
- Security through isolation is a key advantage of microkernel architecture
- Performance optimization, particularly of IPC, is critical for usable microkernel systems
- Formal verification offers promise for high-assurance system components

These insights inform the design and implementation of the MobyDick OS shell interface, presented in subsequent chapters. The research contributes to filling identified gaps, particularly in educational microkernel operating systems with complete, well-documented shell implementations.

## References

Accetta, M., Baron, R., Bolosky, W., Golub, D., Rashid, R., Tevanian, A., & Young, M. (1986). Mach: A new kernel foundation for UNIX development. *Proceedings of the Summer 1986 USENIX Conference*, 93-112.

Aho, A. V., Lam, M. S., Sethi, R., & Ullman, J. D. (2006). *Compilers: Principles, techniques, and tools* (2nd ed.). Addison-Wesley.

Ammann, P., & Offutt, J. (2016). *Introduction to software testing* (2nd ed.). Cambridge University Press.

Appavoo, J., Hui, K., Soules, C. A., Wisniewski, R. W., da Silva, D. M., Krieger, O., ... & Auslander, M. (2003). Enabling autonomic behavior in systems software with hot swapping. *IBM Systems Journal*, 42(1), 60-76.

Bach, M. J. (1986). *The design of the UNIX operating system*. Prentice-Hall.

Baumann, A., Barham, P., Dagand, P. E., Harris, T., Isaacs, R., Peter, S., ... & Singhania, N. (2009). The multikernel: a new OS architecture for scalable multicore systems. *Proceedings of the ACM SIGOPS 22nd Symposium on Operating Systems Principles*, 29-44.

Beizer, B. (1995). *Black-box testing: Techniques for functional testing of software and systems*. John Wiley & Sons.

Bellard, F. (2005). QEMU, a fast and portable dynamic translator. *USENIX Annual Technical Conference, FREENIX Track*, 41-46.

Bershad, B. N., Anderson, T. E., Lazowska, E. D., & Levy, H. M. (1990). Lightweight remote procedure call. *ACM Transactions on Computer Systems*, 8(1), 37-55.

Bishop, M. (2003). *Computer security: Art and science*. Addison-Wesley.

Cantrill, B. M., Shapiro, M. W., & Leventhal, A. H. (2004). Dynamic instrumentation of production systems. *USENIX Annual Technical Conference*, 15-28.

Chen, H., Wagner, D., & Dean, D. (2002). Setuid demystified. *USENIX Security Symposium*, 171-190.

Chen, J. B., & Bershad, B. N. (1993). The impact of operating system structure on memory system performance. *ACM SIGOPS Operating Systems Review*, 27(5), 120-133.

Cooper, A., Reimann, R., Cronin, D., & Noessel, C. (2014). *About face: The essentials of interaction design* (4th ed.). John Wiley & Sons.

Cox, R., Kaashoek, M. F., & Morris, R. (2017). *xv6: A simple, Unix-like teaching operating system*. MIT.

Drysdale, D. (2014). The definitive guide to Linux system calls. *LWN.net*. https://lwn.net/Articles/604287/

Duff, T. (1990). Rc—A shell for Plan 9 and UNIX systems. *Proceedings of the Summer 1990 UKUUG Conference*, 21-33.

Goodheart, B., & Cox, J. (1994). *The magic garden explained: The internals of UNIX System V Release 4*. Prentice Hall.

Hardy, N. (1985). The confused deputy: (or why capabilities might have been invented). *ACM SIGOPS Operating Systems Review*, 19(4), 36-38.

Härtig, H., Hohmuth, M., Liedtke, J., Schönberg, S., & Wolter, J. (1997). The performance of μ-kernel-based systems. *ACM SIGOPS Operating Systems Review*, 31(5), 66-77.

Herder, J. N., Bos, H., Gras, B., Homburg, P., & Tanenbaum, A. S. (2006). MINIX 3: A highly reliable, self-repairing operating system. *ACM SIGOPS Operating Systems Review*, 40(3), 80-89.

Herder, J. N., Bos, H., Gras, B., Homburg, P., & Tanenbaum, A. S. (2009). Fault isolation for device drivers. *2009 IEEE/IFIP International Conference on Dependable Systems & Networks*, 33-42.

Hildebrand, D. (1992). An architectural overview of QNX. *Proceedings of the Workshop on Micro-kernels and Other Kernel Architectures*, 113-126.

Hogsberg, M. (2005). *Fish: The friendly interactive shell*. https://fishshell.com

Hohmuth, M., Peter, M., Härtig, H., & Shapiro, J. S. (2004). Reducing TCB size by using untrusted components: Small kernels versus virtual-machine monitors. *Proceedings of the 11th Workshop on ACM SIGOPS European Workshop*, Article 22.

IEEE. (2018). *IEEE Std 1003.1-2017 (POSIX.1-2017)*. IEEE Computer Society.

Intel. (2021). *Intel® 64 and IA-32 Architectures Software Developer's Manual*. Intel Corporation.

Joy, W. (1980). An introduction to the C shell. *UNIX User's Supplementary Documents*, University of California, Berkeley.

Klein, G., Elphinstone, K., Heiser, G., Andronick, J., Cock, D., Derrin, P., ... & Winwood, S. (2009). seL4: Formal verification of an OS kernel. *Proceedings of the ACM SIGOPS 22nd Symposium on Operating Systems Principles*, 207-220.

Klein, G., Andronick, J., Elphinstone, K., Murray, T., Sewell, T., Kolanski, R., & Heiser, G. (2014). Comprehensive formal verification of an OS microkernel. *ACM Transactions on Computer Systems*, 32(1), 1-70.

Klein, G., Andronick, J., Fernandez, M., Kuz, I., Murray, T., & Heiser, G. (2018). Formally verified software in the real world. *Communications of the ACM*, 61(10), 68-77.

Leslie, I. M., McAuley, D., Black, R., Roscoe, T., Barham, P., Evers, D., ... & Neugebauer, R. (1996). The design and implementation of an operating system to support distributed multimedia applications. *IEEE Journal on Selected Areas in Communications*, 14(7), 1280-1297.

Levy, H. M. (1984). *Capability-based computer systems*. Digital Press.

Li, T., Baumberger, D., Koufaty, D. A., & Hahn, S. (2007). Efficient operating system scheduling for performance-asymmetric multi-core architectures. *Proceedings of the 2007 ACM/IEEE Conference on Supercomputing*, Article 53.

Liedtke, J. (1993). Improving IPC by kernel design. *ACM SIGOPS Operating Systems Review*, 27(5), 175-188.

Liedtke, J. (1995). On micro-kernel construction. *ACM SIGOPS Operating Systems Review*, 29(5), 237-250.

Liedtke, J. (1996). Toward real microkernels. *Communications of the ACM*, 39(9), 70-77.

Love, R. (2010). *Linux kernel development* (3rd ed.). Addison-Wesley.

Lozi, J. P., David, F. M., Thomas, G., Lawall, J., & Muller, G. (2016). Remote core locking: Migrating critical-section execution to improve the performance of multithreaded applications. *USENIX Annual Technical Conference*, 65-77.

Mandt, T. K. (2008). *Kernel attacks through user-mode callbacks*. Uninformed Research.

McKusick, M. K., & Neville-Neil, G. V. (2014). *The design and implementation of the FreeBSD operating system* (2nd ed.). Addison-Wesley.

Murray, T., Matichuk, D., Brassil, M., Gammie, P., Bourke, T., Seefried, S., ... & Heiser, G. (2013). seL4: From general purpose to a proof of information flow enforcement. *2013 IEEE Symposium on Security and Privacy*, 415-429.

Nielsen, J. (1994). *Usability engineering*. Morgan Kaufmann.

Norman, D. A. (2013). *The design of everyday things: Revised and expanded edition*. Basic Books.

Oakley, A. (2006). *Monad (AKA PowerShell)*. O'Reilly Media.

Pai, V. S., Druschel, P., & Zwaenepoel, W. (2000). IO-Lite: A unified I/O buffering and caching system. *ACM Transactions on Computer Systems*, 18(1), 37-66.

Pike, R., & Kernighan, B. W. (1984). Program design in the UNIX environment. *AT&T Bell Laboratories Technical Journal*, 63(8), 1595-1605.

Provos, N., Friedl, M., & Honeyman, P. (2003). Preventing privilege escalation. *USENIX Security Symposium*, 231-242.

Ramey, C., & Fox, B. (2020). *Bash reference manual*. Free Software Foundation.

Raymond, E. S. (2003). *The art of Unix programming*. Addison-Wesley.

Ritchie, D. M., & Thompson, K. (1974). The UNIX time-sharing system. *Communications of the ACM*, 17(7), 365-375.

Rochkind, M. J. (2004). *Advanced UNIX programming* (2nd ed.). Addison-Wesley.

Rosenberg, J. B. (1996). *How debuggers work: Algorithms, data structures, and architecture*. John Wiley & Sons.

Russinovich, M. E., Solomon, D. A., & Ionescu, A. (2017). *Windows internals, Part 1: System architecture, processes, threads, memory management, and more* (7th ed.). Microsoft Press.

Shapiro, J. S., Smith, J. M., & Farber, D. J. (1999). EROS: A fast capability system. *ACM SIGOPS Operating Systems Review*, 33(5), 170-185.

Shneiderman, B., Plaisant, C., Cohen, M., Jacobs, S., Elmqvist, N., & Diakopoulos, N. (2016). *Designing the user interface: Strategies for effective human-computer interaction* (6th ed.). Pearson.

Silberschatz, A., Galvin, P. B., & Gagne, G. (2018). *Operating system concepts* (10th ed.). John Wiley & Sons.

Stevens, W. R. (1992). *Advanced programming in the UNIX environment*. Addison-Wesley.

Stevens, W. R., & Rago, S. A. (2013). *Advanced programming in the UNIX environment* (3rd ed.). Addison-Wesley.

Tanenbaum, A. S., Herder, J. N., & Bos, H. (2006). Can we make operating systems reliable and secure? *Computer*, 39(5), 44-51.

Tanenbaum, A. S., & Wetherall, D. J. (2011). *Computer networks* (5th ed.). Prentice Hall.

Tanenbaum, A. S., & Woodhull, A. S. (2006). *Operating systems: Design and implementation* (3rd ed.). Prentice Hall.

Tsai, C. C., Jain, B., Abdul, N. A., & Porter, D. E. (2014). A study of modern Linux API usage and compatibility: What to support when you're supporting. *Proceedings of the Ninth European Conference on Computer Systems*, Article 16.

Uhlig, R., Neiger, G., Rodgers, D., Santoni, A. L., Martins, F. C., Anderson, A. V., ... & Smith, L. (2005). Intel virtualization technology. *Computer*, 38(5), 48-56.

von Behren, R., Condit, J., Zhou, F., Necula, G. C., & Brewer, E. (2003). Capriccio: Scalable threads for internet services. *Proceedings of the Nineteenth ACM Symposium on Operating Systems Principles*, 268-281.

Wheeler, D. A. (2015). *Secure programming HOWTO*. Linux Documentation Project.

Wulf, W., Cohen, E., Corwin, W., Jones, A., Levin, R., Pierson, C., & Pollack, F. (1974). HYDRA: The kernel of a multiprocessor operating system. *Communications of the ACM*, 17(6), 337-345.

Yodaiken, V. (1999). The RTLinux manifesto. *Proceedings of the 5th Linux Expo*.

Zalewski, M. (2014). *American fuzzy lop (AFL)*. http://lcamtuf.coredump.cx/afl/

---

*End of Chapter 2*
