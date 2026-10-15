#!/bin/bash

set -e

PWD=$(pwd)

# Build all user programs first
${PWD}/build-all-user-programs.sh

# Build kernel stages
${PWD}/build-stage1.sh
${PWD}/build-stage0.sh
