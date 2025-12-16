#!/bin/bash 

set -e
set -x

QEMU=qemu-system-i386
SRC_ROOT=`pwd`
IMG_DIR="$SRC_ROOT/sysimage"
KERNEL="mobydick"
DEBUG_FLAGS="-g" #-DZONE_MEM_DEBUG"
CFLAGS="$DEBUG_FLAGS -ffreestanding -nostdlib -m32 -O2 -fno-stack-protector -std=gnu99 -Wall -Wextra"
LDFLAGS="-ffreestanding -nostdlib"
LIBS="-lgcc"
INCLUDES="-I. -I $SRC_ROOT -I $SRC_ROOT/include -I $SRC_ROOT/memory -I $SRC_ROOT/kernel"
GCC_COMPILER=i386-elf-gcc
GCC_LINKER=i386-elf-ld
GCC_OBJCOPY=i386-elf-objcopy

cd "$SRC_ROOT/boot"
$GCC_COMPILER $CFLAGS -c boot.S $INCLUDES

cd "$SRC_ROOT/memory"
$GCC_COMPILER $CFLAGS -c vmem_sys.c   $INCLUDES
$GCC_COMPILER $CFLAGS -c malloc.c   $INCLUDES
$GCC_COMPILER $CFLAGS -c mem.c   $INCLUDES
$GCC_COMPILER $CFLAGS -c zone.c   $INCLUDES

cd "$SRC_ROOT/kernel"
#Process all the code generating scripts before compiling anything,
GEN_OBJ=$(./build_int_list.sh interrupts.h)
$GCC_COMPILER $CFLAGS -c "$GEN_OBJ.c" $INCLUDES 
$GCC_COMPILER $CFLAGS -c kernel.c $INCLUDES 
$GCC_COMPILER $CFLAGS -c util.c   $INCLUDES
$GCC_COMPILER $CFLAGS -c i8259.c   $INCLUDES
$GCC_COMPILER $CFLAGS -c descr_tbls.c $INCLUDES 
$GCC_COMPILER $CFLAGS -c isr.S $INCLUDES 
$GCC_COMPILER $CFLAGS -c interrupts.c $INCLUDES 
$GCC_COMPILER $CFLAGS -S interrupts.c $INCLUDES 
$GCC_COMPILER $CFLAGS -c printk.c $INCLUDES
cd "$SRC_ROOT/drivers"
$GCC_COMPILER $CFLAGS -c early-vga.c $INCLUDES
cd "$SRC_ROOT"
$GCC_COMPILER -I "$SRC_ROOT/boot" $CFLAGS $LDFLAGS -T linker.ld -o "$KERNEL.elf" \
	"$SRC_ROOT/boot/boot.o" \
	"$SRC_ROOT/kernel/interrupts.o" \
	"$SRC_ROOT/kernel/isr.o" \
	"$SRC_ROOT/kernel/$GEN_OBJ.o" \
	"$SRC_ROOT/kernel/descr_tbls.o" \
	"$SRC_ROOT/kernel/kernel.o" \
	"$SRC_ROOT/kernel/util.o" \
	"$SRC_ROOT/kernel/i8259.o" \
	"$SRC_ROOT/drivers/early-vga.o" \
	"$SRC_ROOT/kernel/printk.o" \
	"$SRC_ROOT/memory/vmem_sys.o" \
	"$SRC_ROOT/memory/malloc.o" \
	"$SRC_ROOT/memory/mem.o" \
	"$SRC_ROOT/memory/zone.o" \
	$LIBS

$GCC_OBJCOPY --only-keep-debug "$KERNEL.elf" "$KERNEL.sym"
$GCC_OBJCOPY --strip-debug "$KERNEL.elf"
$GCC_OBJCOPY -O binary "$KERNEL.elf" "$KERNEL.bin"

#start Qemu with kernel image
${QEMU} -kernel $KERNEL.elf  -m 2048M

