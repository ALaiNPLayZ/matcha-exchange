#!/usr/bin/env bash
# Matcha build driver (run inside WSL Ubuntu).
#
# Sources are canonical on the Windows drive; 9P makes builds there ~4-70x slower
# (measured in docs/build-log/001-bootstrap.md), so this script mirrors the tree
# to WSL-native ext4 and builds there.
#
#   tools/wsl-build.sh            sync + configure + build
#   tools/wsl-build.sh test       ... + run ctest
#   tools/wsl-build.sh bench      ... + run the benchmark suite
#   BUILD_TYPE=Debug tools/wsl-build.sh test
#
# Big data files stay on /mnt/d (sequential streaming is 9P-friendly); tools
# find them via $MATCHA_DATA.
set -euo pipefail

SRC='/mnt/d/Quant prep/projects/project-1-exchange/'
DST="$HOME/matcha/"
export MATCHA_DATA="${MATCHA_DATA:-${SRC}data}"

rsync -a --delete --exclude=build --exclude=data --exclude=.git "$SRC" "$DST"
cd "$DST"

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE="${BUILD_TYPE:-Release}" >/dev/null
cmake --build build

case "${1:-}" in
    test)  ctest --test-dir build --output-on-failure ;;
    bench) ./build/bench/matcha_bench ;;
    "")    ;;
    *)     echo "usage: $0 [test|bench]" >&2; exit 2 ;;
esac
