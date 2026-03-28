# MobyDick OS: Single Task Architecture Analysis

## Executive Summary

MobyDick OS currently implements a **single user task architecture** where only ONE user-space process can exist at any given time. This document explains this architectural limitation, its implications for inter-process communication (IPC), and the requirements for evolving to a multi-process system.

---

## Table of Contents

1. [Current Architecture](#current-architecture)
2. [Code Evidence](#code-evidence)
3. [Limitations and Constraints](#limitations-and-constraints)
4. [Impact on IPC Mechanisms](#impact-on-ipc-mechanisms)
5. [Comparison: Single vs Multi-Process](#comparison-single-vs-multi-process)
6. [Evolution Roadmap](#evolution-roadmap)

---

## 1. Current Architecture

### 1.1 The Global Singleton Pattern

The entire operating system is built around a **single global pointer** to the current user task:

```c
// Defined in kernel/user.c and syscall/syscall.c
task_t *user_task = NULL;
```

This global variable is referenced throughout the kernel:
- **Page fault handler** (`memory/page.c`) - for address translation
- **All syscall handlers** (`kernel/syscall_*.c`) - for context access
- **Signal delivery** (`kernel/signal.c`) - for delivering signals
- **Memory operations** (`copy_from_user`, `copy_to_user`) - for data transfer
- **Timer handlers** (`kernel/syscall_timer.c`) - for timer management

### 1.2 Task Replacement Model

When switching between programs (e.g., shell → testio → init), the OS follows a **replacement pattern**:

```c
// From kernel/syscall_exec.c
int do_exec(uint32_t prog_id) {
    // Step 1: Destroy the current task
    if (user_task) {
        task_free(user_task);
        user_task = NULL;
    }
    
    // Step 2: Load and replace with new program
    exec_user2(img_addr);
    
    // There is never more than one task
}
```

**Key Point**: The old task is **completely destroyed** before the new one is created. There is no overlap, no coexistence, no concurrency.

### 1.3 What Exists vs What Doesn't

#### ✅ What IS Implemented

```c
// Task structure for ONE process
struct __task__ {
    addr_t entry_addr;           // Program entry point
    addr_t stack_top;            // Stack pointer
    addr_t stack_bot;            // Stack base
    uint64_t cr3;                // Page table pointer
    uint32_t pending_signal;     // Current pending signal
    addr_t image_base_addr;      // Memory base
    // ... execution context fields
};
```

#### ❌ What is MISSING

```c
// NO process table
task_t *process_table[MAX_PROCESSES];  // Does not exist

// NO task queue or list
LIST_HEAD(task_list) running_tasks;    // Does not exist
QUEUE_ALLOC(task_t) ready_queue;       // Does not exist

// NO process identification
struct __task__ {
    // pid_t pid;                // ❌ No process ID
    // pid_t parent_pid;         // ❌ No parent tracking
    // task_state_t state;       // ❌ No RUNNING/READY/BLOCKED states
    // LIST_ENTRY(task_t) next;  // ❌ No linking to other tasks
    // priority_t priority;      // ❌ No scheduling priority
    // uid_t uid;                // ❌ No user ownership
};
```

---

## 2. Code Evidence

### 2.1 Task Creation and Destruction

**Task creation** (`kernel/task.c`):
```c
task_t* task_new() {
    task_t *task_ptr = zone_alloc(task_z, NULL, 0);
    if (!task_ptr)
        goto out;
    
    // Initialize ONE task's fields
    LIST_INIT(&(task_ptr->seg_list));
    task_ptr->nr_segments = 0;
    task_ptr->entry_addr = 0;
    task_ptr->pending_signal = 0;
    task_ptr->utmr_count = 0;
    // ... no PID assignment, no process table insertion
    
out:
    return task_ptr;
}
```

**Task loading** (`kernel/user.c`):
```c
task_t* exec_user2(void *img_addr) {
    task_t *task = task_new();
    // ... setup memory, load ELF image ...
    
    // Assign to THE global singleton
    user_task = task;
    
    // Switch to it (never returns)
    switch_to_user(task);
    
    return task;
}
```

### 2.2 Developer Comments Confirm Design

From `kernel/task.c`:
```c
//TODO: Do we need a zone for each of these memory chunks. Because we 
//don't have many processes (just one user space process). Therefore 
//may be it is better to use the power of two allocator (kmalloc) to
//lower the overhead of zone allocator.
```

**Analysis**: The developers explicitly acknowledge having "just one user space process" and optimize memory allocation accordingly.

### 2.3 User-Space "Scheduler" is Not Multi-Process

The user-space scheduler (`user/sched/simple-rr/scheduler.c`) might seem to support multiple tasks, but it actually implements **cooperative multitasking within a single process**:

```c
// This is lambda/coroutine scheduling, NOT process scheduling
void schedule() {
    // Save current lambda context
    sched.current->ctx = *((ucontext_t*)uc);
    
    // Pick next lambda (still in SAME process)
    sched.current = &(sched.ready_q[sched.rdy_h]);
    
    // Context switch (within same address space)
    setcontext(&(sched.current->ctx));
}
```

This is similar to **green threads** or **coroutines** - lightweight execution contexts that share the same process address space.

---

## 3. Limitations and Constraints

### 3.1 Cannot Run Multiple Programs Simultaneously

**Current Behavior**:
```
Time T0: Shell is running (user_task → shell)
Time T1: User executes "exec testio"
         → Shell is destroyed
         → testio is loaded
Time T2: testio is running (user_task → testio)
         → Shell no longer exists
```

**What You CANNOT Do**:
- Run shell AND testio at the same time
- Background processes (`command &`)
- Parallel execution
- Server processes listening while user runs commands

### 3.2 No Process Creation Primitives

**Missing System Calls**:

| Syscall | Purpose | Status |
|---------|---------|--------|
| `fork()` | Duplicate current process | ❌ Not implemented |
| `clone()` | Create child process/thread | ❌ Not implemented |
| `execve()` | Replace process image | ⚠️ Partial (exec_program replaces global task) |
| `wait()`/`waitpid()` | Wait for child termination | ❌ Not implemented (no children) |
| `getpid()` | Get process ID | ❌ Not implemented (no PIDs) |
| `getppid()` | Get parent process ID | ❌ Not implemented (no hierarchy) |
| `kill(pid, sig)` | Send signal to process | ❌ Not implemented (no target PIDs) |

### 3.3 No Job Control

Traditional shell features that require multiple processes:

```bash
# Background jobs - requires 2+ processes running
mobydick> long_command &          # ❌ Cannot implement
[1] 12345                         # ❌ No PID to show
mobydick> jobs                    # ❌ No job table
[1]+ Running    long_command &    # ❌ Impossible

# Job suspension - requires process state management
mobydick> Ctrl+Z                  # ❌ No SIGTSTP handler
[1]+ Stopped    long_command      # ❌ No state tracking
mobydick> bg                      # ❌ Cannot resume background
mobydick> fg                      # ❌ Cannot resume foreground

# Pipelines - requires 2+ concurrent processes
mobydick> cat file | grep pattern # ❌ Cannot create pipe
                                   # ❌ Cannot fork for each command
```

### 3.4 No True Concurrency

**Scenario**: User wants to run a web server while using the shell

**Expected behavior** (multi-process OS):
```
Process 1: HTTP server listening on port 80
Process 2: Shell accepting user commands
Both run concurrently, time-sliced by scheduler
```

**MobyDick behavior**:
```
T0: Start server → server running, shell destroyed
T1: User has NO shell access, server holds CPU
T2: Kill server to get shell back
Cannot have both simultaneously
```

---

## 4. Impact on IPC Mechanisms

### 4.1 Signals - Limited to Self-Signaling

**What Works** ✅:
```c
// Timer signals within the same process
void timer_handler(ktimer_handler_t *t) {
    signal_deliver(SIGRTMIN, KEXIT_SYSEXIT);  // Signal self
}

// Fault signals to self
void page_fault_handler(...) {
    signal_deliver(SIGSEGV, KEXIT_IRET);      // Signal self
}
```

**What Doesn't Work** ❌:
```c
// Cannot signal another process (no other processes exist!)
int kill(pid_t pid, int sig) {
    // ❌ Cannot implement - no process table to lookup PID
    // ❌ Cannot implement - no signal routing mechanism
    // ❌ Cannot implement - no target task to deliver to
}

// Cannot handle child process events
void sigchld_handler(int sig) {
    // ❌ Never called - cannot fork children
    wait(&status);  // ❌ No children to wait for
}

// Cannot implement job control signals
void sigtstp_handler(int sig) {
    // ❌ No process to suspend
    // ❌ No process state to change
}
```

### 4.2 Pipes - Impossible Without Multiple Processes

**Why pipes fail**:
```c
// Conceptual pipe implementation (CANNOT work in MobyDick)
int pipe(int pipefd[2]) {
    // Create pipe buffer - this part works
    create_pipe_buffer(&pipefd[0], &pipefd[1]);
    
    // Fork child process to run second command
    pid_t child = fork();  // ❌ No fork() syscall
    
    if (child == 0) {
        // Child: writer
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        exec("cat", "file");  // ❌ Destroys entire task
    } else {
        // Parent: reader
        close(pipefd[1]);
        dup2(pipefd[0], STDIN_FILENO);
        exec("grep", "pattern");  // ❌ Destroys entire task
    }
    // Both processes needed simultaneously - impossible
}
```

### 4.3 Shared Memory - No Protection Between Processes

Since there's only one process:
- All memory is "shared" within that process
- No need for explicit shared memory segments
- But also no inter-process memory sharing possible
- Cannot implement producer-consumer patterns across processes

### 4.4 Message Queues - No Destination Process

```c
// Message queue requires multiple processes
struct msg {
    long msg_type;
    char msg_data[256];
};

// Send message
msgsnd(queue_id, &msg, sizeof(msg), 0);  
// ❌ Who receives it? No other process exists

// Receive message
msgrcv(queue_id, &msg, sizeof(msg), 0, 0);  
// ❌ Same process sending and receiving? Pointless
```

---

## 5. Comparison: Single vs Multi-Process

### 5.1 Architecture Comparison Table

| Feature | Single Task (MobyDick) | Multi-Process OS |
|---------|------------------------|------------------|
| **Process Model** | One global `user_task` pointer | Process table with multiple tasks |
| **Task Switching** | Destroy old, create new | Context switch between existing |
| **Concurrency** | Sequential execution only | True concurrent execution |
| **Process Creation** | None (`exec` replaces) | `fork()`, `clone()` |
| **Process IDs** | Not applicable | PID allocation and tracking |
| **Parent-Child** | No hierarchy | Process tree with parent/child |
| **Scheduling** | Single task runs to completion | Time-slicing, priority-based |
| **Memory Isolation** | One address space | Multiple isolated address spaces |
| **IPC - Signals** | Self-signaling only | Inter-process signal delivery |
| **IPC - Pipes** | Not possible | Full pipe support |
| **IPC - Shared Memory** | All memory shared | Explicit shared segments |
| **Job Control** | Not supported | Background, suspend, resume |
| **Resource Sharing** | N/A | Fair scheduling, quotas |

### 5.2 Execution Model Comparison

**Single Task Model** (MobyDick):
```
Timeline:
|----[Shell]----| DESTROY | ----[TestIO]----| DESTROY | ----[Init]----|
                    ↑                            ↑
              exec_program()              exec_program()

Only one program exists at any moment
```

**Multi-Process Model** (Linux, etc.):
```
Timeline:
Process 1: |----[Shell]-------------------------------------|
Process 2:           |----[ls]---|
Process 3:                  |----[grep]---|
Process 4:                         |----[cat]-----------|
Process 5:                                    |--[vim]-----|

Multiple programs coexist and are time-sliced
```

---

## 6. Evolution Roadmap

To evolve from single-task to multi-process architecture, MobyDick would need:

### 6.1 Phase 1: Process Management Infrastructure

**1. Process Table**
```c
#define MAX_PROCESSES 256

typedef struct {
    pid_t pid;
    task_t *task;
    proc_state_t state;  // RUNNING, READY, BLOCKED, ZOMBIE
    pid_t parent_pid;
    LIST_ENTRY(proc_t) proc_link;
} proc_t;

proc_t *process_table[MAX_PROCESSES];
LIST_HEAD(proc_list) all_processes;
```

**2. PID Allocation**
```c
pid_t next_pid = 1;

pid_t allocate_pid() {
    // Find unused PID
    // Add to process table
    // Return PID
}

void free_pid(pid_t pid) {
    // Remove from process table
    // Mark PID as available
}
```

**3. Task Structure Enhancement**
```c
struct __task__ {
    // Existing fields...
    addr_t entry_addr;
    uint64_t cr3;
    
    // NEW process management fields
    pid_t pid;
    pid_t parent_pid;
    proc_state_t state;
    priority_t priority;
    uid_t uid;
    gid_t gid;
    LIST_ENTRY(__task__) task_link;
    
    // Child process tracking
    LIST_HEAD(,__task__) children;
    task_t *parent;
    
    // Exit status
    int exit_code;
    uint8_t is_zombie;
};
```

### 6.2 Phase 2: Process Creation Syscalls

**1. fork() Implementation**
```c
pid_t syscall_fork() {
    // 1. Allocate new task_t
    task_t *child = task_new();
    
    // 2. Copy parent's address space (copy-on-write)
    copy_address_space(user_task, child);
    
    // 3. Copy parent's registers/context
    copy_execution_context(user_task, child);
    
    // 4. Assign new PID
    child->pid = allocate_pid();
    child->parent_pid = user_task->pid;
    
    // 5. Add to process table and ready queue
    add_to_process_table(child);
    enqueue_ready(child);
    
    // 6. Return: 0 to child, child_pid to parent
    return child->pid;
}
```

**2. execve() Enhancement**
```c
int syscall_execve(const char *path, char *argv[], char *envp[]) {
    // Keep same PID, replace address space
    // Load new ELF image into CURRENT task
    // Don't destroy task - just replace contents
    task_load_image(user_task, path, ELF_PIE);
    
    // Jump to new entry point
    jump_to_entry(user_task->entry_addr);
}
```

**3. wait() / waitpid()**
```c
pid_t syscall_wait(int *status) {
    // Block until any child exits
    task_t *child = find_zombie_child(user_task);
    if (!child) {
        user_task->state = PROC_BLOCKED_WAIT;
        schedule();  // Switch to another process
    }
    
    // Child exited, return its PID and status
    *status = child->exit_code;
    pid_t child_pid = child->pid;
    task_free(child);
    return child_pid;
}
```

### 6.3 Phase 3: Scheduler Enhancement

**1. Replace Global Singleton with Scheduler**
```c
// Remove: task_t *user_task = NULL;
// Add:
task_t *current_task = NULL;
QUEUE_ALLOC(task_t) ready_queue;
LIST_HEAD(blocked_list) blocked_tasks;
```

**2. Context Switching**
```c
void schedule() {
    // Save current task's context
    save_context(current_task);
    
    // Add to appropriate queue
    if (current_task->state == PROC_RUNNING) {
        current_task->state = PROC_READY;
        enqueue_ready(current_task);
    }
    
    // Select next task
    task_t *next = dequeue_ready();
    next->state = PROC_RUNNING;
    
    // Switch page tables and registers
    current_task = next;
    switch_context(next);
}
```

**3. Timer-Based Preemption**
```c
void timer_interrupt_handler() {
    // Quantum expired, force context switch
    schedule();
}
```

### 6.4 Phase 4: Signal Routing

**1. Per-Process Signal Handling**
```c
int syscall_kill(pid_t pid, int signum) {
    // Lookup target process
    task_t *target = find_task_by_pid(pid);
    if (!target)
        return -ESRCH;
    
    // Check permissions
    if (!can_signal(current_task, target))
        return -EPERM;
    
    // Deliver signal to target
    target->pending_signals |= (1 << signum);
    
    // If target is blocked, wake it
    if (target->state == PROC_BLOCKED) {
        target->state = PROC_READY;
        enqueue_ready(target);
    }
    
    return 0;
}
```

**2. Signal Delivery Before Return to Userspace**
```c
void return_to_userspace(task_t *task) {
    // Check for pending signals
    if (task->pending_signals) {
        int signum = find_highest_priority_signal(task);
        deliver_signal(task, signum);
    }
    
    // Restore user context and return
    restore_user_context(task);
}
```

### 6.5 Phase 5: IPC Mechanisms

**1. Pipes**
```c
int syscall_pipe(int pipefd[2]) {
    pipe_t *pipe = create_pipe();
    
    pipefd[0] = allocate_fd(current_task, pipe, O_RDONLY);
    pipefd[1] = allocate_fd(current_task, pipe, O_WRONLY);
    
    return 0;
}

// Now fork() can create reader/writer processes
```

**2. Shared Memory**
```c
void *syscall_shmat(int shmid, const void *addr, int flags) {
    shm_segment_t *shm = lookup_shm(shmid);
    
    // Map into current process address space
    map_shared_memory(current_task, shm, addr);
    
    return addr;
}
```

**3. Message Queues**
```c
int syscall_msgsnd(int msqid, const void *msgp, size_t msgsz) {
    msgq_t *queue = lookup_msgq(msqid);
    
    // Add message to queue
    enqueue_message(queue, msgp, msgsz);
    
    // Wake any blocked receivers
    wakeup_blocked_receivers(queue);
    
    return 0;
}
```

### 6.6 Implementation Effort Estimate

| Phase | Complexity | Estimated Effort | Dependencies |
|-------|-----------|------------------|--------------|
| Phase 1: Process Table | Medium | 2-3 weeks | Memory allocator, data structures |
| Phase 2: fork/exec | High | 4-6 weeks | Phase 1, copy-on-write paging |
| Phase 3: Scheduler | High | 4-5 weeks | Phase 1, timer interrupts |
| Phase 4: Signal Routing | Medium | 2-3 weeks | Phase 1, existing signal code |
| Phase 5: IPC | Medium-High | 3-4 weeks | Phase 1-4 complete |
| **Total** | **High** | **15-21 weeks** | Full-time development |

---

## 7. Conclusion

### 7.1 Current State Summary

MobyDick OS implements a **minimal, single-task architecture** designed to:
- Execute one user program at a time
- Support basic syscalls (I/O, timers, signals)
- Demonstrate OS fundamentals (paging, privilege levels, interrupts)

This architecture is **intentional** - a stepping stone in OS development focused on correctness and stability before complexity.

### 7.2 Key Takeaways

1. **Only one `user_task` exists globally** - no concurrent processes
2. **Program switching destroys and replaces** - not concurrent execution
3. **Signals work for self-notification** - cannot signal other processes
4. **IPC requires multiple processes** - fundamentally incompatible with current design
5. **Evolution is possible but requires major refactoring** - 15-21 weeks estimated effort

### 7.3 Recommendations

**For Learning/Education**:
- Current architecture is excellent for understanding OS basics
- Simplicity aids debugging and comprehension
- Good foundation for learning syscalls, paging, signals

**For Production Use**:
- Must implement multi-process support
- Follow phased evolution roadmap
- Consider copy-on-write optimization for fork()
- Implement proper scheduler with priority queues

**For IPC Development**:
- Signals currently useful only for timer/fault handling
- Pipes, message queues, shared memory cannot be implemented yet
- Focus on Phase 1-3 first before IPC mechanisms

### 7.4 References

**Relevant Source Files**:
- `kernel/task.c` - Task allocation/management
- `kernel/user.c` - User task initialization
- `kernel/syscall_exec.c` - Program switching
- `include/task.h` - Task structure definition
- `syscall/syscall.c` - Global user_task declaration

**Related Documentation**:
- `SHELL_IMPLEMENTATION.md` - Shell architecture
- `PROGRAM_SWITCHING.md` - Program execution model
- `PROJECT_ANALYSIS.md` - Overall system analysis

---

*Document Version: 1.0*  
*Last Updated: January 11, 2026*  
*MobyDick OS - Educational Operating System Project*
