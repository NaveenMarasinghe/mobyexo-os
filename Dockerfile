FROM ubuntu:16.04
#FROM ubuntu:18.10
LABEL maintainer="Udayanga Wickramasinghe <mastershield2007@gmail.com>"
ARG KERNEL_VERSION=4.4.52
ARG KERNEL_CONFIG=kernel-config
#ARG KERNEL_CONFIG=tiny-config

#############################
# Install Packaged Software #
#############################

WORKDIR /home
# Software for all autograding images
RUN apt-get update && apt-get install -y \
    build-essential \
    initramfs-tools \
    gcc \
    gcc-multilib \
    grub2 \
    libcr-dev \
    make \
    vim \
    gawk\
 && apt-get -y autoremove && rm -rf /var/lib/apt/lists/*
 #&& gcc /autodriver.c -o /usr/bin/autodriver \
 #&& chmod +x /build_toolchain.sh && /build_toolchain.sh && pip install simplejson && rm -rf /var/lib/apt/lists/* \

ADD ./ /home/MDkernel

RUN cd /home/MDkernel

#####################
# Environment Setup #
#####################


ENV MALLOC_PERTURB_=
ENV GIT_SSL_NO_VERIFY=1
