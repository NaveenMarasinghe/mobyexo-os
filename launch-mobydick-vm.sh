#!/bin/bash

set -e

trap "exit" SIGHUP SIGINT SIGTERM SIGKILL

MOBYDICK_IMG=sysimage/mobydick.img
#VNC="-vnc :20"
VNC=""
#GDB="-s -S"
#GDB=""

if [ $# -gt 0 ]; then
	if [[ $1 == "-g" ]]; then
	  GDB="-s -S"
	else
	  VNC="-vnc :$1"
	fi
fi

CPU_DUMP=""
#CPU_DUMP="-d cpu -D qemu.log"
#CPU_DUMP="-d guest_errors"
#CPU="Nehalem"
CPU="SandyBridge"
#CPU="host"
if [ -f 'qemu.log' ]; then rm qemu.log
fi
# Separate serial (for debug output) from display (for keyboard input)
cmd="qemu-system-x86_64 $CPU_DUMP $GDB -rtc base=utc -drive file="${MOBYDICK_IMG}",index=0,media=disk,format=raw -cpu ${CPU} -smp cores=4,threads=1,sockets=1 -serial stdio -boot a -m 4G ${VNC}"
#cmd="qemu-kvm $CPU_DUMP $GDB -drive file="${MOBYDICK_IMG}",index=0,media=disk,format=raw -cpu ${CPU} -serial mon:stdio -boot a -m 4G ${VNC}"
echo $cmd
$cmd &
wait

