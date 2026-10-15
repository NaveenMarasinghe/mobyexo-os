#include <syscall_exec.h>
#include <user.h>
#include <printk.h>

extern task_t *user_task;
extern addr_t stack_top;

// External references to binary programs compiled into kernel
extern addr_t _binary_init_start;
extern addr_t _binary_shell_start;
extern addr_t _binary_testio_start;

void syscall_exec(uint32_t prog_id) {
    printk("syscall_exec: Switching to program ID %d\n", prog_id);
    do_exec(prog_id);
}

int do_exec(uint32_t prog_id) {
    void *img_addr = NULL;
    const char *prog_name = "unknown";
    
    // Determine which program to load
    switch (prog_id) {
        case PROG_INIT:
            img_addr = (void*)&_binary_init_start;
            prog_name = "init";
            break;
        case PROG_SHELL:
            img_addr = (void*)&_binary_shell_start;
            prog_name = "shell";
            break;
        case PROG_TESTIO:
            img_addr = (void*)&_binary_testio_start;
            prog_name = "testio";
            break;
        default:
            printk("do_exec: Invalid program ID %d\n", prog_id);
            // Fall back to reloading shell
            img_addr = (void*)&_binary_shell_start;
            prog_name = "shell (fallback)";
            break;
    }
    
    if (img_addr) {
        printk("do_exec: Loading program '%s' at %p\n", prog_name, img_addr);
        
        // Free the current task
        if (user_task) {
            task_free(user_task);
            user_task = NULL;
        }
        
        // Reset kernel stack and load new program
        // This function never returns - it jumps to the new program
        addr_t st_addr = (addr_t)&stack_top;
        __asm__ __volatile__ (
            "movq %0, %%rsp\n"      // Reset kernel stack
            "movq %1, %%rdi\n"      // Pass img_addr as first argument
            "callq exec_user2\n"    // Load and execute new program
            :
            :"m"(st_addr), "r"(img_addr)
            :"rdi"
        );
    } else {
        printk("do_exec: Failed to load program, reloading current task\n");
        // Reload current program if switch failed
        extern void reload_user();
        addr_t st_addr = (addr_t)&stack_top;
        __asm__ __volatile__ (
            "movq %1, %%rdi\n"
            "movq %0, %%rsp\n"
            "callq reload_user"
            :
            :"m"(st_addr), "m"(user_task)
        );
    }
    
    return 0;
}
