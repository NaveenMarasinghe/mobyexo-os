#!/bin/bash 

if [ "$#" -lt 1 ]; then
    echo "Must specify an install prefix!"
    exit
fi

PREFIX=$1
PKG_INSTALLER="brew install"
SYSTEM_GCC="gcc-5" #note : do NOT use the clang version 
SYSTEM_GXX="g++-5" #note : do NOT use the clang version 

# enable to test the run
DRY_RUN="no"
#DRY_RUN="yes"

#pre-requisite => brew or any package installer
#1. install dependencies gcc-4 or 5, auto tools, etc
#2. install bin utils  //cross toolchain - objcopy, strip, etc 
#3. install gcc-6.3.0 // cross compiling for i386
#4. install qemu-i386

DLDIR=$(mktemp -d mobydick_mactools.XXXXXXX --tmpdir=/tmp)
SAVEDIR=$PWD
SAVEPATH=$PATH
PATH=${PREFIX}/bin:$SAVEPATH



#step 1.
if [ $DRY_RUN = "yes" ]; then
  echo "[dry run - skipping dependencies]"
  echo "${PKG_INSTALLER} gcc"
  echo "${PKG_INSTALLER} glib"
  echo "${PKG_INSTALLER} gthread"
  echo "${PKG_INSTALLER} automake"
  echo "${PKG_INSTALLER} libtool"
else
  ${PKG_INSTALLER} gcc
  ${PKG_INSTALLER} glib
  ${PKG_INSTALLER} gthread
  ${PKG_INSTALLER} automake
  ${PKG_INSTALLER} libtool
fi

#step 2. ; 3. ; 4.
BINUTILS=binutils-2.27
GCC32=gcc-6.3.0
GCC64=gcc-6.3.0
QEMU32=qemu-2.7.0
GRUB_TAG=2.02-beta3
GRUB=grub-${GRUB_TAG}
GDB=gdb-patched-64bit-lngmode

BINUTILS_PARAMS="--target=i386-elf --disable-nls CC=${SYSTEM_GCC} CXX=${SYSTEM_GXX} --disable-werror --enable-languages=c --without-headers"
GCC32_PARAMS="--target=i386-elf --disable-nls CC=${SYSTEM_GCC} CXX=${SYSTEM_GXX} --disable-werror --enable-languages=c --without-headers --disable-shared --disable-multilib --disable-decimal-float --disable-threads --disable-libmudflap --disable-libssp --disable-libgomp --disable-libquadmath --disable-target-libiberty --disable-target-zlib  --without-pppl --without-cloog"
GCC64_PARAMS="--target=x86_64-elf --disable-nls CC=${SYSTEM_GCC} CXX=${SYSTEM_GXX} --disable-werror --enable-languages=c --without-headers --disable-shared --disable-multilib --disable-decimal-float --disable-threads --disable-libmudflap --disable-libssp --disable-libgomp --disable-libquadmath --disable-target-libiberty --disable-target-zlib  --without-pppl --without-cloog"
QEMU32_PARAMS="--enable-cocoa --target-list=i386-softmmu,arm-softmmu,x86_64-softmmu --disable-vnc --cc=${SYSTEM_GCC} --cxx=${SYSTEM_GXX} --host-cc=${SYSTEM_GCC} --audio-drv-list="
GRUB_PARAMS="--target=i386-elf --with-platform=pc"
GDB_PARAMS="--target=x86_64-pc-linux-gnu --with-python=yes --enable-tui --with-curses --disable-nls --disable-werror --disable-gas --disable-binutils --disable-ld --disable-gprof"



CMD="wget -O"
if ! type "wget" > /dev/null; then
  CMD="curl -o"
fi
GET_CMD_BINUTILS="${CMD} ${DLDIR}/${BINUTILS}.tar.gz http://ftp.gnu.org/gnu/binutils/${BINUTILS}.tar.gz"
GET_CMD_GCC32="${CMD} ${DLDIR}/${GCC32}.tar.gz http://ftp.gnu.org/gnu/gcc/gcc-6.3.0/${GCC32}.tar.gz"
GET_CMD_GCC64="${CMD} ${DLDIR}/${GCC32}.tar.gz http://ftp.gnu.org/gnu/gcc/gcc-6.3.0/${GCC64}.tar.gz"
GET_CMD_QEMU32="${CMD} ${DLDIR}/${QEMU32}.tar.gz http://wiki.qemu-project.org/download/${QEMU32}.tar.bz2"
GET_CMD_GRUB="${CMD} ${DLDIR}/${GRUB}.tar.gz http://git.savannah.gnu.org/cgit/grub.git/snapshot/${GRUB}.tar.gz" 
GET_CMD_GDB="git clone --depth 1 https://github.com/uswick/gdb-patched-64bit-lngmode.git ${DLDIR}"

packages=()
packages+=("$BINUTILS")
packages+=("$GCC32")
packages+=("$GCC64")
packages+=("$QEMU32")
packages+=("$GRUB")
packages+=("$GDB")

download=()
download+=("$GET_CMD_BINUTILS")
download+=("$GET_CMD_GCC32")
download+=("$GET_CMD_GCC64")
download+=("$GET_CMD_QEMU32")
download+=("$GET_CMD_GRUB")
download+=("$GET_CMD_GDB")

parameters=()
parameters+=("$BINUTILS_PARAMS")
parameters+=("$GCC32_PARAMS")
parameters+=("$GCC64_PARAMS")
parameters+=("$QEMU32_PARAMS")
parameters+=("$GRUB_PARAMS")
parameters+=("$GDB_PARAMS")

idx=0
for d in "${download[@]}";do
  pkg=${packages[$idx]}
  idx=$(($idx+1))	
  if [ $DRY_RUN = "yes" ]; then
    echo -n "Downloading ${pkg} to ${DLDIR}..."
    echo "done"
    continue
  fi
  $d
  echo "done"
done

cd $DLDIR

idx=0
OLD_PATH=$PATH
#for PKG in $BINUTILS $GCC32 $QEMU32 $GRUB $GDB; do
for PKG in "${packages[@]}";do
    #get params
    pkg_params=${parameters[$idx]}
    idx=$(($idx+1))	

    INSTALL_OPT="--prefix"
    if [ $PKG = "${QEMU32}" ]; then
      INSTALL_OPT="--prefix"
      echo "[qemu install]"
    fi

    if [ $DRY_RUN = "yes" ]; then
      echo ""	    
      echo "[dry run -- $PKG, pkg number :[$idx] ...]"
      echo "[../configure ${INSTALL_OPT}=${PREFIX} ${pkg_params}]"
      echo "[done. dry run completed for ${PKG} to build path : ${PWD}]"
      continue
    fi

    unzip_cmd="tar -xf ${PKG}.tar.gz"
    if [ $PKG = "${GDB}" ]; then
      unzip_cmd=""
    fi
    # extract if compressed file
    $unzip_cmd

    cd $PKG
    mkdir BUILD_${PKG}
    cd BUILD_${PKG}
    
    
    if [ $PKG = "${GRUB}" ]; then
      pushd ..
      PATH="${PREFIX}/bin":$PATH
      ./autogen.sh
      popd
    fi


    echo -n "Installing $PKG..."
    ../configure ${INSTALL_OPT}=${PREFIX} ${pkg_params}
    make -j 4 && make install

    if [ $PKG = "${GRUB}" ]; then
      PATH=$OLD_PATH
    fi
    cd ../../
    echo "done"
done

PATH=$SAVEPATH
cd $SAVEDIR
rm -rf $DLDIR

cat <<EOF

==================================================================================
Packages installed to:

$PREFIX.  

Update your PATH environment variable to use the gnu/gcc toolchain + QEMU + grub for i386/x86_64.

For example:
   $ export PATH=${PREFIX}/bin:${PREFIX}/sbin:\$PATH
EOF
