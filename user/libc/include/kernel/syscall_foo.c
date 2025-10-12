#include <syscall_foo.h>
#include <printk.h>
#include <apic.h>

int foo(int64_t input) {
    printk("LAMBDA: %i!\n", input);
    return ++input;
}

