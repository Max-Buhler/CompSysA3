#!/bin/bash
# Usage: ./test.sh [--dab | --fda | --ecab | --jmp | --sys] [path-to-riscv-simulator]
#   --dab   only test 0dab-9dab
#   --fda   only test FdA (Fda0iiii)
#   --ecab  only test Ecab (conditional jumps)
#   --jmp   only test FdaA (jmp d,a,i)
#   --sys   only test A000 (syscall)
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
    --ecab) DEFS="-DONLY_ECAB" ;;
    --jmp) DEFS="-DONLY_JMP" ;;
    --sys) DEFS="-DONLY_SYS" ;;
    -h|--help) sed -n '2,11p' "$0"; exit 0 ;;
    *) SIM="$arg" ;;
  esac
done
SIM=${SIM:-$(cat path.txt)}
OUT=$(mktemp -d)/test.elf
${TOOLCHAIN_PREFIX}gcc -march=rv32im -mabi=ilp32 -fno-tree-loop-distribute-patterns \
  -static -nostartfiles -nostdlib $DEFS -I./ test.c lib.c -o "$OUT"
echo "Simulator: $SIM"
$SIM "$OUT"
