#!/usr/bin/env bash

set -e

if [ $# -ne 1 ]; then
    echo "Usage: ./build.sh <file.cpp>"
    exit 1
fi

src="$1"
exe="${src%.cpp}"

g++ \
    -g \
    -std=c++20 \
    -Wall \
    -Wextra \
    -Wpedantic \
    -Wshadow \
    -Wconversion \
    -Iinclude \
    -g \
    "$src" \
    -o "$exe"

echo "Build successful: ./$exe"
