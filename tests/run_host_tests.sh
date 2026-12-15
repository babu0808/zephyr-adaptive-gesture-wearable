#!/usr/bin/env sh

set -eu

BUILD_DIR="${1:-build-host-tests}"

cmake -S tests -B "$BUILD_DIR"
cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure
