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
AR="${PREFIX}"ar
echo $OBJCOPY

# Get the directory where this script is located
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
SRC_ROOT="$SCRIPT_DIR"

STAGE_DEF="-DSTAGE_1"
MODE="-DLONGMODE"
BUILD_FLAGS="$STAGE_DEF $MODE"

if [ ${MODE} == "-DLONGMODE" ]; then
	ARCH="-m64"
else
	ARCH="-m32"
fi

DEBUG_FLAGS="-g"
CFLAGS="$BUILD_FLAGS $ARCH $DEBUG_FLAGS -O1 -fPIC -mno-sse -ffreestanding -nostdlib -fno-strict-aliasing -fno-stack-protector -std=gnu99 -Wall -Wextra -Wno-unused-parameter"
LDFLAGS="-ffreestanding -nostdlib -static"
LIBS="-lgcc"
INCLUDES="-I. -I $SRC_ROOT/shell -I $SRC_ROOT/libc/include -I $SRC_ROOT/libc/include/kernel -I $SRC_ROOT/sched/simple-rr -I $SRC_ROOT/../include"
DISABLED_WARNINGS="-Wno-missing-braces"

# Build libc if not already built
if [ ! -f "$SRC_ROOT/libc/libc.a" ]; then
    pushd "$SRC_ROOT/libc"
    $CC $CFLAGS -c signal_user.c $INCLUDES
    $CC $CFLAGS -c syscall_user.c $INCLUDES
    $CC $CFLAGS -c syscall.S $INCLUDES
    $AR rcs libc.a syscall_user.o signal_user.o syscall.o
    popd
fi

# Build shell
pushd "$SRC_ROOT/shell"
$CC $CFLAGS -fPIE -c shell_start.S $INCLUDES
$CC $CFLAGS -fPIE -c shell.c $INCLUDES
$CC $ARCH $CFLAGS -pie -N -T shell.ld -o shell shell.o shell_start.o "$SRC_ROOT/libc/libc.a" $LIBS
$OBJCOPY --only-keep-debug shell shell.sym
$OBJCOPY -I binary -O elf64-x86-64 -B i386 shell shell-blob.o 
popd
