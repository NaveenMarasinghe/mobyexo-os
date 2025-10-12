# MobyDick Operating System - Project Analysis

## Overview

**MobyDick** is a custom x86/x86_64 operating system kernel written primarily in C and assembly language. It's designed as an educational/research operating system that demonstrates modern OS concepts including multi-stage booting, 64-bit long mode operation, advanced interrupt handling, memory management, and driver frameworks.

## Architecture

### Multi-Stage Boot Process

The MobyDick kernel uses a sophisticated two-stage boot process:

- **Stage 0**: Initial 32-bit kernel that:
  - Sets up basic systems and hardware initialization
  - Decompresses the Stage 1 kernel using gzip decompression
  - Transitions from 32-bit to 64-bit long mode
  - Located in `kernel/kernel-stage0.c`

- **Stage 1**: Full 64-bit long mode kernel with:
  - Advanced memory management
  - Full driver support
  - System call interface
  - User space process management
  - Located in `kernel/kernel-stage1.c`

### Core Components

#### Memory Management
- **Virtual Memory System** (`memory/vmem_sys.c`)
- **Memory Allocation** with custom malloc implementation (`memory/malloc.c`)
- **Page-based Memory Management** (`memory/page.c`)
- **Memory Zones** for different memory regions (`memory/zone.c`)
- **Memory Mapping** and address space management

#### Hardware Support

##### CPU Architecture
- **x86/x86_64**: Full support for both 32-bit and 64-bit modes
- **CPUID Detection**: CPU feature detection and capability querying
- **Long Mode**: 64-bit operation with proper page tables
- **Descriptor Tables**: GDT and IDT management

##### Interrupt Management
- **APIC/IO-APIC**: Advanced Programmable Interrupt Controller support
- **Legacy PIC**: i8259 Programmable Interrupt Controller
- **Interrupt Handlers**: Custom interrupt service routines
- **Timer Systems**: 
  - APIC timer for high-precision timing
  - i8253 PIT (Programmable Interval Timer)

##### Device Support
- **ACPI**: Advanced Configuration and Power Interface
- **Input Devices**: i8042 keyboard controller (AT keyboard)
- **Serial Communication**: Early UART support for debugging
- **Display**: VGA text mode support
- **CMOS**: Real-time clock and configuration

#### Process Management
- **Task Creation**: Dynamic task allocation and management
- **User Space Support**: Separate user and kernel address spaces
- **Context Switching**: Full CPU state preservation between tasks
- **Signal Handling**: POSIX-like signal implementation
- **ELF Loading**: Support for ELF32 and ELF64 executable formats

#### System Call Interface
- **Custom Syscall Framework**: Using sysenter/sysexit instructions
- **POSIX Compatibility**: Standard system calls like exit, signal handling
- **Timer Functions**: High-resolution timer system calls
- **User-Kernel Transition**: Secure privilege level switching

#### Device Driver Framework
- **Modular Architecture**: Similar to FreeBSD's device framework
- **Device Bus System**: Hierarchical device organization
- **Driver Loading**: Dynamic driver module management
- **Probe/Attach Model**: Standard device discovery and initialization

## Build System

### Cross-Platform Support
- **Linux**: Native build support with standard toolchain
- **macOS**: Cross-compilation support with i386-elf/x86_64-elf toolchain
- **Docker**: Containerized builds for consistent environment

### Build Targets

#### Main Build Commands
```bash
# Build the complete OS
./build.sh

# Build using Docker (recommended for macOS)
make all install

# Run in QEMU emulator
make qemu
make qemu-curses
make qemu-launch
```

#### Build Scripts
- **`build.sh`**: Main build script that calls stage-specific builds
- **`build-stage0.sh`**: Builds the initial 32-bit kernel
- **`build-stage1.sh`**: Builds the full 64-bit kernel
- **`build_qemu.sh`**: Quick build for QEMU testing
- **`build_no_stage.sh`**: Single-stage build (alternative approach)

#### Bootloader Integration
- **GRUB**: Uses GRUB2 as the primary bootloader
- **Multiboot**: Compliant with multiboot specification
- **Disk Images**: Creates bootable EXT2 or FAT32 disk images

## Key Features

### Advanced OS Concepts
1. **Memory Protection**: Separate user and kernel address spaces
2. **Preemptive Multitasking**: Timer-based task scheduling
3. **Interrupt-Driven I/O**: Asynchronous device communication
4. **Modular Design**: Loadable kernel modules
5. **POSIX Compliance**: Standard Unix-like system call interface

### Development Features
- **Kernel Testing Framework** (`kernel/ktests.c`)
- **Debug Symbol Support**: Full debugging information preservation
- **Module System**: Dynamic loading of kernel components
- **Comprehensive Logging**: Early boot and runtime debugging

### Hardware Abstraction
- **Device Abstraction Layer**: Generic device interface
- **Bus Management**: PCI and platform device support
- **Driver Model**: Standardized driver interface
- **Resource Management**: IRQ, I/O port, and memory management

## File Structure

```
mobydick-main/
├── boot/              # Boot loader and early initialization
├── kernel/            # Core kernel implementation
├── memory/            # Memory management subsystem
├── drivers/           # Hardware device drivers
├── syscall/           # System call implementation
├── user/              # User space programs and libraries
├── include/           # Header files and API definitions
├── abi/               # Application Binary Interface
├── utils/             # Utility functions and libraries
└── doc/               # Documentation and diagrams
```

## Target Environment

### Hardware Requirements
- **Architecture**: x86 or x86_64 processor
- **Memory**: Minimum 4GB RAM (configurable)
- **Storage**: Bootable disk or disk image
- **Boot**: BIOS or UEFI firmware

### Virtualization Support
- **QEMU**: Primary testing platform
- **Bochs**: Alternative emulator support
- **VirtualBox/VMware**: Should work with standard settings
- **Real Hardware**: Can boot on actual x86/x86_64 machines

### Boot Methods
- **GRUB**: Primary bootloader with multiboot support
- **Direct Boot**: Can be loaded directly by compatible bootloaders
- **Network Boot**: Potential PXE support (requires configuration)

## Educational Value

MobyDick serves as an excellent learning platform for:

1. **Operating System Design**: Understanding kernel architecture
2. **Low-Level Programming**: Assembly language and hardware interaction
3. **Memory Management**: Virtual memory and paging mechanisms
4. **Device Drivers**: Hardware abstraction and driver development
5. **System Programming**: Kernel-level C programming
6. **Boot Process**: Understanding how computers start up
7. **Cross-Platform Development**: Building for different architectures

## Development Workflow

### Quick Start
1. Clone the repository
2. Install build dependencies (GCC toolchain, QEMU)
3. Run `./build.sh` to build the kernel
4. Use `make qemu` to test in emulator
5. Modify code and rebuild to see changes

### Advanced Development
1. Use `make interactive` for Docker-based development
2. Examine `kernel/ktests.c` for testing framework
3. Add new drivers in `drivers/` directory
4. Extend system calls in `syscall/` directory
5. Test on real hardware for production validation

This operating system represents a comprehensive implementation of modern OS concepts and serves as both a functional kernel and an educational resource for understanding operating system internals.
