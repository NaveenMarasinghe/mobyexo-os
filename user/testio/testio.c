#include <syscall_user.h>

void main() {
    char buffer[256];
    
    // Test write
    write(1, "MobyDick I/O Test Program\n", 27);
    write(1, "Type something and press Enter: ", 33);
    
    // Test read
    int bytes_read = read(0, buffer, sizeof(buffer));
    
    // Echo what was read
    write(1, "You typed: ", 11);
    write(1, buffer, bytes_read);
    
    write(1, "\nTest complete. Exiting...\n", 28);
    exit(0);
}
