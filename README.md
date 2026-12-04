# To run the xPack stuff:

npm install --global xpm@latest 
xpm install

# To check the binary symlink and architecture

./xpacks/.bin/riscv-none-elf-gcc --version

# Compile dummy RISC-V object file

echo 'int main(void) { return 0; }' | ./xpacks/.bin/riscv-none-elf-gcc -x c - -c
-o /tmp/test_riscv.o && file /tmp/test_riscv.o && rm /tmp/test_riscv.o

# To run on MAX machine:

../CompSysGit/compSys-e2026/tools/riscv-sim/sim-linux interpreter.elf
