#!/bin/bash
set -e

mkdir -p build
cd build
cmake ..
make -j4

# Install configuration
mkdir -p bin/conf
mkdir -p bin/log
cp ../quick/modules.json bin/conf/
