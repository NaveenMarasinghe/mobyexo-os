#!/bin/bash
# Complete build script to enable all three programs

set -e

echo "========================================="
echo " Building All User Programs"
echo "========================================="

cd /home/vboxuser/Documents/mobidick/mobydick-os

# Build all user programs
echo "Building init..."
./user/build-init.sh

echo "Building shell..."
./user/build-shell.sh

echo "Building testio..."
./user/build-testio.sh

echo ""
echo "========================================="
echo " All user programs built successfully!"
echo "========================================="
echo ""
echo "To enable all programs in kernel:"
echo "1. Update kernel/syscall_exec.c to reference all binaries"
echo "2. Run ./build-stage1.sh"
echo "3. Run ./build_qemu.sh"
echo ""
echo "Or run: ./enable-all-programs.sh"
