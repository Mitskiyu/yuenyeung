#!/bin/sh
set -e
cd "$(dirname "$0")"

if [ "$1" = "release" ]
then
    flags="-O2 -DNDEBUG"
else
    flags="-O0"
fi

mkdir -p build
cd build
clang++ $flags -std=c++2c -Wall -Wextra -g -I ../src -o yuenyeung ../src/main.cpp
