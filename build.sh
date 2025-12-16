#!/bin/bash

set -e

PWD=$(pwd)
${PWD}/build-stage1.sh
${PWD}/build-stage0.sh
