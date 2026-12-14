#!/bin/bash
# Usage: ./test.sh [--fda | --dab] [path-to-riscv-simulator]
#   --fda   only test FdA (Fda0iiii)
#   --dab   only test 0dab-9dab
#   (no flag: test everything)
# Default simulator comes from path.txt; override with the last argument, e.g. on Linux:
#   ./test.sh ../CompSysGit/compSys-e2026/tools/riscv-sim/sim-linux
set -e
cd "$(dirname "$0")"
TOOLCHAIN_PREFIX=${TOOLCHAIN_PREFIX:-./xpacks/.bin/riscv-none-elf-}
DEFS=""
SIM=""
for arg in "$@"; do
  case "$arg" in
    --fda) DEFS="-DONLY_FDA" ;;
    --dab) DEFS="-DONLY_DAB" ;;
    -h|--help) sed -n '2,8p' "$0"; exit 0 ;;
    *) SIM="$arg" ;;
  esac
done
SIM=${SIM:-$(cat path.txt)}
OUT=$(mktemp -d)/test.elf
${TOOLCHAIN_PREFIX}gcc -march=rv32im -mabi=ilp32 -fno-tree-loop-distribute-patterns \
  -static -nostartfiles -nostdlib $DEFS -I./ test.c lib.c -o "$OUT"
echo "Simulator: $SIM"
$SIM "$OUT"
