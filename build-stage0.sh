#!/bin/bash

set -e
set -x

PLATFORM=`uname`
PREFIX=""

if [ ${PLATFORM} == 'Darwin' ]; then
	PREFIX="i386-elf-"
fi

QEMU=qemu-system-i386
MKFS_EXT2="mkfs -t ext4"
CC="${PREFIX}"gcc
OBJCOPY="${PREFIX}"objcopy
echo $OBJCOPY

SRC_ROOT=`pwd`
IMG_DIR="$SRC_ROOT/sysimage"
KERNEL="mobydick"
KERNEL_IMG="${IMG_DIR}/${KERNEL}.img"

DEBUG_FLAGS="-g" #-DZONE_MEM_DEBUG"
STAGE_DEF="-DSTAGE_0"
WARNINGS="-Wall -Wextra -Wstrict-aliasing"
CFLAGS="$DEBUG_FLAGS $STAGE_DEF -ffreestanding -nostdlib -m32 -O3 -fno-strict-aliasing -fno-stack-protector -std=gnu99 $WARNINGS"
LDFLAGS="-ffreestanding -nostdlib -static"
LIBS="-static-libgcc -lgcc"
INCLUDES="-I. -I $SRC_ROOT -I $SRC_ROOT/include -I $SRC_ROOT/memory -I $SRC_ROOT/kernel"
DISABLED_WARNINGS="-Wno-missing-braces"

function linux_build_filesystem() {
	# Clean up any previous mounts and loop devices
	echo "Cleaning up previous build artifacts..."
	sudo umount "$IMG_DIR/mnt" 2>/dev/null || true
	sudo kpartx -d "${KERNEL_IMG}" 2>/dev/null || true
	rm -f "${KERNEL_IMG}"
	
	dd if=/dev/zero of="${KERNEL_IMG}" bs=1 count=0 seek=30M
        sudo parted -s "${KERNEL_IMG}" -s mklabel msdos
        sudo parted -s "${KERNEL_IMG}" mkpart primary ext2 1 28
        sudo parted -s "${KERNEL_IMG}" set 1 boot on 
        LOOP_DEV=$(sudo kpartx -av "${KERNEL_IMG}" |  egrep -o 'loop[0-9]+p[0-9]+')
	
	# Wait for device mapper to be ready
	sleep 1
	sudo udevadm settle 2>/dev/null || true
	
	# Verify the device exists before formatting
	if [ ! -e "/dev/mapper/${LOOP_DEV}" ]; then
		echo "Error: /dev/mapper/${LOOP_DEV} does not exist"
		ls -la /dev/mapper/
		exit 1
	fi
	
	sudo ${MKFS_EXT2} "/dev/mapper/${LOOP_DEV}" <<EOF
y
EOF
	sudo mount "/dev/mapper/${LOOP_DEV}" "$IMG_DIR/mnt"
	BOOT_DIR="$IMG_DIR/mnt/boot"
	sudo mkdir $BOOT_DIR
	sudo cp mobydick.elf $BOOT_DIR
	sudo mkdir -p "$BOOT_DIR/grub"
	sudo cp grub.cfg "$BOOT_DIR/grub/grub.cfg"
	
	# Detect which GRUB install command is available
	if command -v grub2-install &> /dev/null; then
		GRUB_INSTALL="grub2-install"
	elif command -v grub-install &> /dev/null; then
		GRUB_INSTALL="grub-install"
	else
		echo "Error: GRUB installation command not found (neither grub2-install nor grub-install)"
		exit 1
	fi
	
	# Always use legacy BIOS mode for simplicity and compatibility
	echo "Installing GRUB in legacy BIOS mode (i386-pc)"
	sudo $GRUB_INSTALL --force --target=i386-pc --boot-directory=$BOOT_DIR "${KERNEL_IMG}"
        sudo umount "$IMG_DIR/mnt"
        sudo kpartx -d "${KERNEL_IMG}"
        sync
#sleep 5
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

pushd "$SRC_ROOT/boot"
$CC $CFLAGS -c boot.S $INCLUDES
$CC -Wl,--build-id=none -m16 -ffreestanding -nostdlib -O0 -o boot_16 boot_16.S -T boot_16.ld 
$OBJCOPY -I binary -O elf32-i386 -B i386 boot_16 boot_16-blob.o
$OBJCOPY --rename-section .data=.boot16 boot_16-blob.o
popd

pushd "$SRC_ROOT/memory"
$CC $CFLAGS -c vmem_sys.c   $INCLUDES
$CC $CFLAGS -c malloc.c   $INCLUDES
$CC $CFLAGS -c mem.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c zone.c   $INCLUDES
popd

pushd "$SRC_ROOT/kernel"
#Process all the code generating scripts before compiling anything,
GEN_OBJ=$(./build_int_list.sh $SRC_ROOT/include/interrupts.h)
$CC $CFLAGS -c "$GEN_OBJ.c" $INCLUDES 
$CC $CFLAGS -c kernel-stage0.c $INCLUDES 
$CC $CFLAGS -c descr_tbls.c $INCLUDES 
$CC $CFLAGS -c interrupts.c $INCLUDES 
$CC $CFLAGS -c idt64.c $INCLUDES 
$CC $CFLAGS -c isr.S $INCLUDES 
$CC $CFLAGS -c switch_64.S $INCLUDES 
$CC $CFLAGS -c cpuid.c $DISABLED_WARNINGS $INCLUDES 
$CC $CFLAGS -c module.c $INCLUDES 
$CC $CFLAGS -c printk.c $INCLUDES
$CC $CFLAGS -c early_vga_2.c $INCLUDES
$CC $CFLAGS -c early_uart.c $INCLUDES
$CC $CFLAGS -c task.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c stage1_hole.c $INCLUDES
$CC $CFLAGS -c syscall_foo.c $INCLUDES
popd
pushd "$SRC_ROOT/abi"
$CC $CFLAGS -c elf.c $INCLUDES
$CC $CFLAGS -c elf64.c $INCLUDES
popd
pushd "$SRC_ROOT/utils/gzip"
$CC $CFLAGS -c gzip_stream.c $INCLUDES
$CC $CFLAGS -c gzip_deflate.c $INCLUDES
$CC $CFLAGS -c gzip_header.c $INCLUDES
$CC $CFLAGS -c gzip.c $INCLUDES
popd
#pushd "$SRC_ROOT/syscall"
#$CC $CFLAGS -c syscall.c $DISABLED_WARNINGS $INCLUDES
#popd

$CC -I "$SRC_ROOT/boot" $CFLAGS $LDFLAGS -T linker-stage0.ld -o "$KERNEL.elf" \
	"$SRC_ROOT/boot/boot.o" \
	"$SRC_ROOT/boot/boot_16-blob.o" \
	"$SRC_ROOT/kernel/kernel-stage0.o" \
	"$SRC_ROOT/kernel/descr_tbls.o" \
	"$SRC_ROOT/kernel/isr.o" \
	"$SRC_ROOT/kernel/idt64.o" \
	"$SRC_ROOT/kernel/interrupts.o" \
	"$SRC_ROOT/kernel/$GEN_OBJ.o" \
	"$SRC_ROOT/kernel/switch_64.o" \
	"$SRC_ROOT/kernel/cpuid.o" \
	"$SRC_ROOT/kernel/module.o" \
	"$SRC_ROOT/kernel/early_vga_2.o" \
	"$SRC_ROOT/kernel/early_uart.o" \
	"$SRC_ROOT/kernel/printk.o" \
	"$SRC_ROOT/kernel/task.o" \
	"$SRC_ROOT/kernel/stage1_hole.o" \
	"$SRC_ROOT/memory/vmem_sys.o" \
	"$SRC_ROOT/memory/malloc.o" \
	"$SRC_ROOT/memory/mem.o" \
	"$SRC_ROOT/memory/zone.o" \
	"$SRC_ROOT/abi/elf.o" \
	"$SRC_ROOT/abi/elf64.o" \
	"$SRC_ROOT/utils/gzip/gzip.o" \
	"$SRC_ROOT/utils/gzip/gzip_deflate.o" \
	"$SRC_ROOT/utils/gzip/gzip_header.o" \
	"$SRC_ROOT/utils/gzip/gzip_stream.o" \
	"$SRC_ROOT/$KERNEL-stage1.gz-blob.o" \
	$LIBS

$OBJCOPY --only-keep-debug "$KERNEL.elf" "$KERNEL.sym"
#$OBJCOPY --strip-debug "$KERNEL.elf"
$OBJCOPY -O binary "$KERNEL.elf" "$KERNEL.bin"

cat > ./grub.cfg <<EOF
set root=(hd0,msdos1)
set prefix=(hd0,msdos1)/boot/grub

insmod multiboot
insmod normal

menuentry "MobyDick" {
    multiboot /boot/$KERNEL.elf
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

