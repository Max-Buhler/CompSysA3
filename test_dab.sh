#!/bin/bash
# Usage: ./test_dab.sh [path-to-riscv-simulator]
# Default simulator comes from path.txt; override with $1 (e.g. on Linux:
#   ./test_dab.sh ../CompSysGit/compSys-e2026/tools/riscv-sim/sim-linux)
set -e
cd "$(dirname "$0")"
TOOLCHAIN_PREFIX=${TOOLCHAIN_PREFIX:-./xpacks/.bin/riscv-none-elf-}
SIM=${1:-$(cat path.txt)}
OUT=$(mktemp -d)/test_dab.elf
${TOOLCHAIN_PREFIX}gcc -march=rv32im -mabi=ilp32 -fno-tree-loop-distribute-patterns \
  -static -nostartfiles -nostdlib -I./ test_dab.c lib.c -o "$OUT"
echo "Simulator: $SIM"
$SIM "$OUT"
