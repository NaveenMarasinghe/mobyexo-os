# How to Build and Run MobyDick on a VM

# Linux/Ubuntu

## Building MobyDick on Linux
To build, install kernel and grub on an EXT2 image run...

```
$ ./build.sh
```
# Mac/OSX
Native binary installation support on OSX is limited due to various toolchain and library issues. However, you can still check mobydick on OSX if you have QEMU and docker already installed on the system.

To prepare all container and Mobydick image files run...
```
$ make all install
```

Once image files are prepared, Mobydick is ready to run on a OSX or Linux host by running targets `qemu`, `qemu-launch` or `qemu-curses`...
```
$ make qemu
```

## Installing Tools (32bit) Build Dependencies 
To install (32bit) dependencies for running MobyDick on OSX 
use install_tools script. This will install binutils, 
gcc toolchain, qemu and grub 

```
$ ./install_tools.sh /path/to/install 
$ export PATH=/path/to/install/bin:/path/to/install/sbin:$PATH 
```

## Building MobyDick on OSX
To build, install kernel and grub on a FAT32 image run...
```
$ ./build.sh
```

# Running MobyDick on a qemu on Linux/OSX
```
$ ./launch-mobydock-vm.sh
```
# Developer Hints
To learn about MobyDick in-depth please refer to [MobyDick Wiki](https://github.com/wathsalav/MobyDick/wiki)
