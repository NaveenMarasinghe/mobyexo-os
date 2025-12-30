#!/bin/bash

echo "Launching MobyDick OS with Shell..."
echo "=================================="
echo ""
echo "To interact with the shell:"
echo "  - Type commands and press Enter"
echo "  - Try: help, echo hello, clear, exit"
echo ""
echo "To exit QEMU:"
echo "  - Press Ctrl+A then X"
echo ""
echo "Press Enter to start..."
read

cd /home/vboxuser/Documents/mobydick-os

qemu-system-x86_64 \
  -drive file=sysimage/mobydick.img,index=0,media=disk,format=raw \
  -cpu SandyBridge \
  -serial mon:stdio \
  -boot a \
  -m 4G \
  -nographic
