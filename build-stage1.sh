#!/bin/bash 

set -e
set -x

PLATFORM=`uname`
PREFIX=""

if [ ${PLATFORM} == 'Darwin' ]; then
	PREFIX="x86_64-elf-"
fi

CC="${PREFIX}"gcc
OBJCOPY="${PREFIX}"objcopy
echo $OBJCOPY

SRC_ROOT=`pwd`
IMG_DIR="$SRC_ROOT/sysimage"
USER_DIR="$SRC_ROOT/user"
SCHED_LIB="$USER_DIR/sched/simple-rr/libsched-srr.a"

# Link user programs into kernel (only if they exist)
INIT_BIN="$USER_DIR/init/init-blob.o"
SHELL_BIN="$USER_DIR/shell/shell-blob.o"
TESTIO_BIN="$USER_DIR/testio/testio-blob.o"

KERNEL="mobydick-stage1"

STAGE_DEF="-DSTAGE_1"
MODE="-DLONGMODE"
BUILD_FLAGS="$STAGE_DEF $MODE"

if [ ${MODE} == "-DLONGMODE" ]; then
	ARCH="-m64"
else
	ARCH="-m32"
fi

DEBUG_FLAGS="-g" #-g -DZONE_MEM_DEBUG"

#APIC Timer test
APIC_TEST_ON="-D__KTEST_APIC_TIMER__"

#Clock test
CLK_TEST_ON="-D__KTEST_CLK__"

#Kernel Timer wheel test
KTIMER_TEST_ON="-D__KTEST_KTIMER__"
DEBUG_FLAGS="$DEBUG_FLAGS -D__KTIMER_PROFILE__"

#Test features
#KTESTS="$APIC_TEST_ON"
KTESTS="" #"$KTIMER_TEST_ON" #"$CLK_TEST_ON" 

CFLAGS="$BUILD_FLAGS $ARCH $DEBUG_FLAGS -mno-sse -fno-pie -ffreestanding -nostdlib -O1 -fno-strict-aliasing -fno-stack-protector -std=gnu99 -Wall -Wextra -Wno-unused-parameter"

LDFLAGS="-no-pie -N -ffreestanding -nostdlib"
LIBS="-lgcc"
INCLUDES="-I. -I $SRC_ROOT -I $SRC_ROOT/include -I $SRC_ROOT/memory -I $SRC_ROOT/kernel"
DISABLED_WARNINGS="-Wno-missing-braces"
pushd "$SRC_ROOT/boot"
$CC $CFLAGS -c boot_64.S $INCLUDES
popd

pushd "$SRC_ROOT/memory"
$CC $CFLAGS -c vmem_sys.c   $INCLUDES
$CC $CFLAGS -c malloc.c   $INCLUDES
$CC $CFLAGS -c mem.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c zone.c   $INCLUDES
$CC $CFLAGS -c page.c   $INCLUDES
popd

pushd "$SRC_ROOT/kernel"
#Process all the code generating scripts before compiling anything,
GEN_OBJ=$(./build_int_list.sh $SRC_ROOT/include/interrupts.h)
$CC $CFLAGS -c "$GEN_OBJ.c" $INCLUDES 
$CC $KTESTS $CFLAGS -c kernel-stage1.c $INCLUDES 
$CC $CFLAGS -c idt64.c $INCLUDES 
$CC $CFLAGS -c descr_tbls.c $INCLUDES 
$CC $CFLAGS -c cpuid.c $DISABLED_WARNINGS $INCLUDES 
$CC $CFLAGS -c i8259.c   $INCLUDES
$CC $CFLAGS -c apic.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c root_dev.c $DISABLED_WARNINGS $INCLUDES 
$CC $CFLAGS -c bus.c $INCLUDES 
$CC $CFLAGS -c module.c $INCLUDES 
$CC $CFLAGS -c isr.S $INCLUDES 
$CC $CFLAGS -c interrupts.c $INCLUDES 
$CC $CFLAGS -c printk.c $INCLUDES
$CC $CFLAGS -c early_vga_2.c $INCLUDES
$CC $CFLAGS -c early_uart.c $INCLUDES
$CC $CFLAGS -c task.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c task_timer.c $INCLUDES
$CC $CFLAGS -c syscall_foo.c $INCLUDES
$CC $CFLAGS -c syscall_exit.c $INCLUDES
$CC $CFLAGS -c syscall_exec.c $INCLUDES
$CC $CFLAGS -c syscall_signal_return.c $INCLUDES
$CC $CFLAGS -c syscall_timer.c $INCLUDES
$CC $CFLAGS -c syscall_ucontext.c $INCLUDES
$CC $CFLAGS -c syscall_io.c $INCLUDES
$CC $CFLAGS -c keyboard.c $INCLUDES
$CC $CFLAGS -c ucontext.S $INCLUDES 
$CC $CFLAGS -c user.c $INCLUDES
$CC $CFLAGS -c signal.c $INCLUDES
$CC $CFLAGS -c apic_timer.c $INCLUDES
$CC $CFLAGS -c timer.c $INCLUDES
$CC $CFLAGS -c clocks.c $INCLUDES
$CC $CFLAGS -c i8253.c $INCLUDES
$CC $CFLAGS -c acpi.c $INCLUDES
$CC $CFLAGS -c ioapic.c $INCLUDES
$CC $CFLAGS -c cmos.c $INCLUDES
$CC $CFLAGS -c x86_faults.c $INCLUDES
$CC $KTESTS $CFLAGS -c ktests.c $INCLUDES
$OBJCOPY -I binary -O elf64-x86-64 -B i386 "mobydick.banner" "mobydick.banner-blob.o"
popd

pushd "$SRC_ROOT/syscall"
$CC $CFLAGS -c syscall.c $DISABLED_WARNINGS $INCLUDES
$CC $CFLAGS -c sysenter.S $INCLUDES
popd

pushd "$SRC_ROOT/abi"
$CC $CFLAGS -c elf.c $INCLUDES
$CC $CFLAGS -c elf64.c $INCLUDES
popd

pushd "$SRC_ROOT/drivers"
pushd "i8042"
$CC $CFLAGS -D__DRIVER__ -c i8042.c $DISABLED_WARNINGS $INCLUDES
popd
popd

pushd $USER_DIR
pwd
#./build-init.sh
#./build-testio.sh
./build-shell.sh
popd

$CC -I "$SRC_ROOT/boot" $LDFLAGS -N -T linker-stage1.ld -o "$KERNEL.elf" \
	"$SRC_ROOT/boot/boot_64.o" \
	"$SRC_ROOT/kernel/interrupts.o" \
	"$SRC_ROOT/kernel/isr.o" \
	"$SRC_ROOT/kernel/$GEN_OBJ.o" \
	"$SRC_ROOT/kernel/kernel-stage1.o" \
	"$SRC_ROOT/kernel/idt64.o" \
	"$SRC_ROOT/kernel/descr_tbls.o" \
	"$SRC_ROOT/kernel/cpuid.o" \
	"$SRC_ROOT/kernel/i8259.o" \
	"$SRC_ROOT/kernel/apic.o" \
	"$SRC_ROOT/kernel/root_dev.o" \
	"$SRC_ROOT/kernel/module.o" \
	"$SRC_ROOT/kernel/bus.o" \
	"$SRC_ROOT/kernel/early_vga_2.o" \
	"$SRC_ROOT/kernel/early_uart.o" \
	"$SRC_ROOT/kernel/printk.o" \
	"$SRC_ROOT/kernel/task.o" \
	"$SRC_ROOT/kernel/task_timer.o" \
	"$SRC_ROOT/kernel/syscall_foo.o" \
	"$SRC_ROOT/kernel/syscall_exit.o" \
	"$SRC_ROOT/kernel/syscall_exec.o" \
	"$SRC_ROOT/kernel/syscall_signal_return.o" \
	"$SRC_ROOT/kernel/syscall_timer.o" \
	"$SRC_ROOT/kernel/syscall_ucontext.o" \
	"$SRC_ROOT/kernel/syscall_io.o" \
	"$SRC_ROOT/kernel/keyboard.o" \
	"$SRC_ROOT/kernel/ucontext.o" \
	"$SRC_ROOT/kernel/user.o" \
	"$SRC_ROOT/kernel/signal.o" \
	"$SRC_ROOT/kernel/apic_timer.o" \
	"$SRC_ROOT/kernel/timer.o" \
	"$SRC_ROOT/kernel/clocks.o" \
	"$SRC_ROOT/kernel/i8253.o" \
	"$SRC_ROOT/kernel/acpi.o" \
	"$SRC_ROOT/kernel/ioapic.o" \
	"$SRC_ROOT/kernel/mobydick.banner-blob.o" \
	"$SRC_ROOT/kernel/cmos.o" \
	"$SRC_ROOT/kernel/ktests.o" \
	"$SRC_ROOT/kernel/x86_faults.o" \
	"$SRC_ROOT/syscall/syscall.o" \
	"$SRC_ROOT/syscall/sysenter.o" \
	"$SRC_ROOT/drivers/i8042/i8042.o" \
	"$SRC_ROOT/memory/vmem_sys.o" \
	"$SRC_ROOT/memory/malloc.o" \
	"$SRC_ROOT/memory/mem.o" \
	"$SRC_ROOT/memory/zone.o" \
	"$SRC_ROOT/memory/page.o" \
	"$SRC_ROOT/abi/elf.o" \
	"$SRC_ROOT/abi/elf64.o" \
	$INIT_BIN \
	$SHELL_BIN \
	$TESTIO_BIN \
	$LIBS

$OBJCOPY --only-keep-debug "$KERNEL.elf" "$KERNEL.sym"
#$OBJCOPY --strip-debug "$KERNEL.elf"
$OBJCOPY -O binary "$KERNEL.elf" "$KERNEL.bin"

UNCOMP_SIZE=$(du -b "$KERNEL.elf" | awk '{print $1}')
cat << EOF > kernel/stage1_hole.c
#include <util.h>
char mem_hole[$UNCOMP_SIZE];
EOF
if [ -f "$KERNEL.elf.gz" ]; then
rm "$KERNEL.elf.gz"
fi
cp "$KERNEL.elf" "$KERNEL.elf.orig"
gzip "$KERNEL.elf"
$OBJCOPY -I binary -O elf32-i386 -B i386 "$KERNEL.elf.gz" "$KERNEL.gz-blob.o"
$OBJCOPY --rename-section .data=._long_kernel "$KERNEL.gz-blob.o"


