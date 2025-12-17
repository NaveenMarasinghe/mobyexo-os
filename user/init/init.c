#include <syscall_user.h>

void main() {
    // Simple test: call foo syscall multiple times
    foo(100);
    foo(200);
    foo(300);
    
    // Test loop with syscalls
    for (int i = 0; i < 5; i++) {
        foo(i);
    }
    
    // Infinite loop calling foo
    int counter = 0;
    while(1) {
        foo(counter++);
        
        // Small delay loop to slow down output
        for (volatile uint64_t j = 0; j < 0xFFFFF; j++);
        
        // Wrap counter to keep numbers reasonable
        if (counter > 1000) {
            counter = 0;
        }
    }
}
