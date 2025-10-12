BOOT_IMG=mobydick.img
BOOT_ELF=mobydick.elf
CPU="SandyBridge"
IMG_DIR="/home/MDkernel/sysimage"
MOUNT_DIR="/home/MDkernel/mnt"
BOOT_DIRN="boot"
BOOT_DIR="${MOUNT_DIR}/${BOOT_DIRN}"
GRUB_DIRN="grub"
GRUB_DIR="${MOUNT_DIR}/${BOOT_DIRN}/${GRUB_DIRN}"
KERNEL="mobydick"
KERNEL_IMG="${IMG_DIR}/${KERNEL}.img"
MKFS_EXT2=mkfs.ext2

.PHONY: install interactive qemu qemu-curses

all: Dockerfile
	-docker build -f $< -t testmdick .

install: 
	-mkdir -p ${PWD}/sysimage
	-rm -rf sysimage/${BOOT_IMG}
	-docker run --privileged -v ${PWD}/sysimage:/home/boot testmdick \
		/bin/bash -c "cd /home/MDkernel && sed -i 's/sudo//g' build-stage0.sh && rm -rf ${KERNEL_IMG} && ./build.sh; \
			      ${MKFS_EXT2} "${KERNEL_IMG}" && \
			      mkdir -p ${MOUNT_DIR} && \
			      mount -o loop ${KERNEL_IMG} ${MOUNT_DIR} && \
			      sleep 2 && \
			      mkdir -p ${BOOT_DIR} && \
			      mkdir -p ${GRUB_DIR} && \
			      cp ${BOOT_ELF} ${BOOT_DIR} && \
			      head -n 1 grub.cfg > ${GRUB_DIR}/grub.cfg && \
	                      grub-install --force --boot-directory=${BOOT_DIR} --allow-floppy /dev/loop0  && \
			      sleep 2 && \
			      umount /dev/loop0 && \
			      sleep 2 && \
			      cp ${KERNEL_IMG} /home/boot"

interactive: 
	-docker run --privileged -v ${PWD}/sysimage:/home/boot -it testmdick /bin/bash 

qemu:
	-qemu-system-x86_64  -drive file="sysimage/${BOOT_IMG}",index=0,media=disk,format=raw -cpu ${CPU} -serial mon:stdio -boot a -m 4G -nographic

qemu-launch:
	-${PWD}/launch-mobydick-vm.sh 

qemu-curses:
	-qemu-system-x86_64  -drive file="sysimage/${BOOT_IMG}",index=0,media=disk,format=raw -cpu ${CPU} -boot a -m 4G -display curses

clean:
	-docker kill $$(docker ps -q)
	-docker rm $$(docker ps -a -q)

clean-all:
	-docker kill $$(docker ps -q)
	-docker rm $$(docker ps -a -q)
	-docker rmi $$(docker images -q)

