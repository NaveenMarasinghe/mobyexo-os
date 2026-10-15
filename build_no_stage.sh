#!/bin/bash 

set -e
set -x

PLATFORM=`uname`
PREFIX=""

if [ ${PLATFORM} == 'Darwin' ]; then
	PREFIX="i386-elf-"
fi

QEMU=qemu-system-i386
MKFS_EXT2=mkfs.ext2
CC="${PREFIX}"gcc
OBJCOPY="${PREFIX}"objcopy
echo $OBJCOPY

SRC_ROOT=`pwd`
IMG_DIR="$SRC_ROOT/sysimage"
KERNEL="mobydick"
KERNEL_IMG="${IMG_DIR}/${KERNEL}.img"


function linux_build_filesystem() {
	dd if=/dev/zero of="${KERNEL_IMG}" bs=1 count=0 seek=30M
	sudo ${MKFS_EXT2} "${KERNEL_IMG}" <<EOF
y
EOF
	sudo mount -o loop "${KERNEL_IMG}" "$IMG_DIR/mnt"
	BOOT_DIR="$IMG_DIR/mnt/boot"
	sudo mkdir $BOOT_DIR
	sudo cp mobydick.elf $BOOT_DIR
	sudo mkdir -p "$BOOT_DIR/grub"
	sudo cp grub.cfg "$BOOT_DIR/grub"
	LOOP_DEV=$(losetup -a | grep "${KERNEL_IMG}" | awk -F ':' '{print $1}')
	sudo grub-install --force --boot-directory=$BOOT_DIR "$LOOP_DEV"
        sudo umount "$IMG_DIR/mnt"
	sleep 5
}

function darwin_build_filesystem() {
        dd if=/dev/zero of="${KERNEL_IMG}" bs=1 count=0 seek=60m 
	fdisk -i "${KERNEL_IMG}" <<EOF
y
EOF
        att=$(sudo hdiutil attach -imagekey diskimage-class=CRawDiskImage -nomount "${KERNEL_IMG}")
        disk=$(echo ${att} | awk '{print $1}')
	sudo newfs_msdos -F 32 -v MobyDick "$disk"s2
	sudo mount -t msdos "$disk"s2 "$IMG_DIR/mnt"
	BOOT_DIR="$IMG_DIR/mnt/boot"
	sudo mkdir $BOOT_DIR
	sudo cp mobydick.elf $BOOT_DIR
	sudo mkdir -p "$BOOT_DIR/grub"
	sudo cp grub.cfg "$BOOT_DIR/grub"
        sudo grub-install --force --target=i386-pc --boot-directory=$BOOT_DIR "${KERNEL_IMG}" 
	sleep 5
	sudo umount "$IMG_DIR/mnt"
	hdiutil detach "$disk"
}

DEBUG_FLAGS="-g" #-DZONE_MEM_DEBUG"
STAGE_DEF="-DNO_STAGE"
CFLAGS="$DEBUG_FLAGS $STAGE_DEF -ffreestanding -nostdlib -m32 -O2 -fno-strict-aliasing -fno-stack-protector -std=gnu99 -Wall -Wextra"
LDFLAGS="-ffreestanding -nostdlib"
LIBS="-lgcc"
INCLUDES="-I. -I $SRC_ROOT -I $SRC_ROOT/include -I $SRC_ROOT/memory -I $SRC_ROOT/kernel"
DISABLED_WARNINGS="-Wno-missing-braces"
pushd "$SRC_ROOT/boot"
$CC $CFLAGS -c boot.S $INCLUDES
popd

pushd "$SRC_ROOT/memory"
$CC $CFLAGS -c vmem_sys.c   $INCLUDES
$CC $CFLAGS -c malloc.c   $INCLUDES
$CC $CFLAGS -c mem.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c zone.c   $INCLUDES
popd

pushd "$SRC_ROOT/kernel"
#Process all the code generating scripts before compiling anything,
GEN_OBJ=$(./build_int_list.sh interrupts.h)
$CC $CFLAGS -c "$GEN_OBJ.c" $INCLUDES 
$CC $CFLAGS -c kernel.c $INCLUDES 
$CC $CFLAGS -c cpu.c $DISABLED_WARNINGS $INCLUDES 
$CC $CFLAGS -c root_dev.c $DISABLED_WARNINGS $INCLUDES 
$CC $CFLAGS -c bus.c $INCLUDES 
$CC $CFLAGS -c module.c $INCLUDES 
$CC $CFLAGS -c i8259.c   $INCLUDES
$CC $CFLAGS -c descr_tbls.c $INCLUDES 
$CC $CFLAGS -c isr.S $INCLUDES 
$CC $CFLAGS -c interrupts.c $INCLUDES 
$CC $CFLAGS -S interrupts.c $INCLUDES 
$CC $CFLAGS -c printk.c $INCLUDES
$CC $CFLAGS -c early_vga_2.c $INCLUDES
$CC $CFLAGS -c early_uart.c $INCLUDES
$CC $CFLAGS -c task.c $DISABLED_WARNINGS $INCLUDES
popd
pushd "$SRC_ROOT/abi"
$CC $CFLAGS -c elf.c $INCLUDES
$CC $CFLAGS -fPIE -c foo.c $INCLUDES
$CC $CFLAGS -fPIE -c foo_start.S $INCLUDES
$CC $CFLAGS -pie -o foo foo.o foo_start.o $LIBS
$OBJCOPY --only-keep-debug foo foo.sym
$OBJCOPY -I binary -O elf32-i386 -B i386 foo foo-blob.o 
popd
pushd "$SRC_ROOT/drivers"
pushd "i8042"
$CC $CFLAGS -D__DRIVER__ -c i8042.c $DISABLED_WARNINGS $INCLUDES
popd
popd
$CC -I "$SRC_ROOT/boot" $CFLAGS $LDFLAGS -T linker.ld -o "$KERNEL.elf" \
	"$SRC_ROOT/boot/boot.o" \
	"$SRC_ROOT/kernel/interrupts.o" \
	"$SRC_ROOT/kernel/isr.o" \
	"$SRC_ROOT/kernel/$GEN_OBJ.o" \
	"$SRC_ROOT/kernel/descr_tbls.o" \
	"$SRC_ROOT/kernel/kernel.o" \
	"$SRC_ROOT/kernel/cpu.o" \
	"$SRC_ROOT/kernel/root_dev.o" \
	"$SRC_ROOT/kernel/module.o" \
	"$SRC_ROOT/kernel/bus.o" \
	"$SRC_ROOT/kernel/i8259.o" \
	"$SRC_ROOT/kernel/early_vga_2.o" \
	"$SRC_ROOT/kernel/early_uart.o" \
	"$SRC_ROOT/kernel/printk.o" \
	"$SRC_ROOT/kernel/task.o" \
	"$SRC_ROOT/drivers/i8042/i8042.o" \
	"$SRC_ROOT/memory/vmem_sys.o" \
	"$SRC_ROOT/memory/malloc.o" \
	"$SRC_ROOT/memory/mem.o" \
	"$SRC_ROOT/memory/zone.o" \
	"$SRC_ROOT/abi/elf.o" \
	"$SRC_ROOT/abi/foo-blob.o" \
	$LIBS

$OBJCOPY --only-keep-debug "$KERNEL.elf" "$KERNEL.sym"
$OBJCOPY --strip-debug "$KERNEL.elf"
$OBJCOPY -O binary "$KERNEL.elf" "$KERNEL.bin"

cat > ./grub.cfg <<EOF
set root=(hd0,msdos1)
set prefix=(hd0,msdos1)/boot/grub2

insmod multiboot
insmod normal

menuentry "MobyDick" {
    multiboot /boot/$KERNEL.elf console=ttyS0
    boot
}
EOF
mkdir -p "$IMG_DIR/mnt"

if [ "$PLATFORM" == "Linux" ]; then
	linux_build_filesystem
fi

if [ "$PLATFORM" == "Darwin" ]; then
	darwin_build_filesystem
fi


