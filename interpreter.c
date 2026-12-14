#include <stdint.h>
#define MAGIC_INSTRUCTION_SIZE_LIMIT_NUMBER_SHOUTOUT_LASSE 11

#if 1
// variant for CompSys simulator compiled with CompSys cross-compiler

#include "lib.h"
void PrintString(const char *str) { print_string(str); }
void PrintNL() { PrintString("\n"); }
void PrintInt(int n) {
  char buffer[20]; // more than plenty
  uns_to_str(buffer, n);
  print_string(buffer);
}
void Exit() { terminate(-1); }

#else

// variant for running without simulation
#include <stdio.h>
#include <stdlib.h>
void PrintNL() { printf("\n"); }
void PrintInt(int num) { printf("%d", num); }
void PrintString(const char *str) { printf("%s", str); }
void Exit() { exit(-1); }
#endif

uint16_t Mem[65536];

uint16_t Regs[16];

// Type of function simulating an instruction
typedef uint16_t (*sim_func)(uint16_t, uint16_t *, uint16_t *);

// Installed simulator functions - one entry for each possible instruction start
// address
sim_func simulators[65536];

uint32_t instructions[65536]
                     [MAGIC_INSTRUCTION_SIZE_LIMIT_NUMBER_SHOUTOUT_LASSE];

void simulate(uint16_t *Mem, uint16_t *Regs);
void PrintString(const char *str);
void Exit();

void init_mem(uint16_t *Mem) { // just an example. Will print fib(20). You can

  Mem[0] = 0xF700; // add immediate to register 7 (sys call type)
  Mem[1] = 0x000B; // add 11 (print int)

  Mem[2] = 0xF300; // add immediate to register 3 (temp)
  Mem[3] = 0x000B; // add 11
  Mem[4] = 0xF400; // add immediate to register 4 (temp)
  Mem[5] = 0x0004; // add 4
  Mem[6] = 0x0234; // r2 = r3 + r4
  Mem[7] = 0xA000; // system call (print Int)

  Mem[8] = 0xF700;  // add immediate to register 7 (sys call type)
  Mem[9] = 0x000C;  // add 12 (new line)
  Mem[10] = 0xA000; // system call (newline)
}

void init_regs(uint16_t *Regs) {
  Regs[0] = 0;       // should appear always as 0
  Regs[15] = 0xFFFF; // stack pointer, should point to end of memory
}

void main() {
  init_mem(Mem);
  init_regs(Regs);
  simulate(Mem, Regs);
  // don't come her, but if we do
  PrintString("Simulation went to 0\n");
  Exit();
}

// little helpers
void syscall();
int eval_condition(int condition, uint16_t x, uint16_t y);

// 0dab - 4dab
uint32_t *dab04(int a, int b, int d, uint16_t PC, int opcode) {
  // start by assembling load and store instructions:
  // we dont have to spread the immediates because the first 5 bytes of I & S
  // type are always continous
  uint32_t load_a = 0x00061583;  // load *regs with unknown offset into a1
  uint32_t load_b = 0x00061683;  // load *regs with unknown offset into a3
  uint32_t store_d = 0x00B61023; // write a1 to *regs with unknown offset

  // load arguments (uint16_t takes two bytes)
  instructions[PC][0] = (a * 2 << 20) | load_a; // lh a1, a(a2)
  instructions[PC][1] = (b * 2 << 20) | load_b; // lh a3, b(a2)
  // Increment PC
  instructions[PC][2] = 0x00150513; // addi a0, a0, 1

  // perform addtion
  switch (opcode) {
  case 0:
    instructions[PC][3] = 0x00d585b3; // add a1, a1, a3
    break;
  case 1:
    instructions[PC][3] = 0x40d585b3; // sub a1, a1, a3
    break;
  case 2:
    instructions[PC][3] = 0x00d5f5b3; // and a1, a1, a3
    break;
  case 3:
    instructions[PC][3] = 0x00d5e5b3; // or a1, a1, a3
    break;
  case 4:
    instructions[PC][3] = 0x00d5c5b3; // xor a1, a1, a3
    break;
  }

  // store result and return
  instructions[PC][4] = (d * 2 << 7) | store_d; // sh a1, d(a2)
  instructions[PC][5] = 0x00008067;             // jalr zero, 0(ra)

  return instructions[PC];
}

// 5dab - 7dab
uint32_t *dab57(int a, int b, int d, uint16_t PC, int opcode) {

  // load arguments (uint16_t takes two bytes)
  instructions[PC][0] = (a * 2 << 20) | 0x00061583; // lh a1, a(a2)
  instructions[PC][1] = (b * 2 << 20) | 0x00065683; // lhu a3, b(a2)

  // Increment PC
  instructions[PC][2] = 0x00150513; // addi a0, a0, 1

  // perform addtion
  switch (opcode) {
  case 5:
    instructions[PC][3] = 0x00d595b3; // sll a1, a1, a3
    break;
  case 6:
    instructions[PC][3] = 0x40d5d5b3; // sra a1, a1, a3
    break;
  case 7:
    // use lhu instead of lh
    instructions[PC][0] = (a * 2 << 20) | 0x00065583; // lhu a1, a(a2)
    instructions[PC][3] = 0x00d5d5b3;                 // srl a1, a1, a3
    break;
  }

  // store result and return
  instructions[PC][4] = (d * 2 << 7) | 0x00B61023; // sh a1, d(a2)
  instructions[PC][5] = 0x00008067;                // jalr zero, 0(ra)

  return instructions[PC];
}

// 8dab - 9dab
uint32_t *dab89(int a, int b, int d, uint16_t PC, int opcode) {
  // Increment PC
  instructions[PC][0] = 0x00150513; // addi a0, a0, 1

  instructions[PC][1] = (a * 2 << 20) | 0x00065683; // lhu a3, a(a2)
  instructions[PC][2] = (b * 2 << 20) | 0x00065703; // lhu a4, b(a2)
  // perform addtion
  switch (opcode) {
  case 8:
    instructions[PC][3] = 0x00169693; // slli a3, a3, 1 (a3 *= 2)
    instructions[PC][4] = 0x00d585b3; // add a1, a1, a3 (a1 += a3)
    instructions[PC][5] = 0x00171713; // slli a4, a4, 1 (a4 *= 2)
    instructions[PC][6] = 0x00e585b3; // add a1, a1, a4 (a1 += a4)
    instructions[PC][7] = 0x00059583; // lh a1, 0(a1)
    instructions[PC][8] = (d * 2 << 7) | 0x00B61023; // sh a1, d(a2)
    break;
  case 9:
    instructions[PC][3] = (d * 2 << 20) | 0x00061603; // lh a2, d(a2)
    instructions[PC][4] = 0x00169693;                 // slli a3, a3, 1
    instructions[PC][5] = 0x00d585b3;                 // add a1, a1, a3
    instructions[PC][6] = 0x00171713;                 // slli a4, a4, 1
    instructions[PC][7] = 0x00e585b3;                 // add a1, a1, a4
    instructions[PC][8] = 0x00c59023;                 // sh a2, 0(a1)
    break;
  }

  instructions[PC][9] = 0x00008067; // jalr zero, 0(ra)
  return instructions[PC];
}

uint32_t *FdA07(int a, uint16_t i, int d, uint16_t PC, int opcode) {
  uint16_t i_mask = 0x0FFF;
  // addi reads the 12-bit immediate as signed (two's complement), so when bit
  // 11 of i is set it subtracts 0x1000 too much; therefore we add 0x800 to i,
  // so if bit 11 is set, it will overflow to bit 12, and it will even out.
  uint16_t i_upper = (i + 0x800) >> 12;
  uint16_t i_lower = (i & i_mask);

  // load argument (uint16_t takes two bytes)
  instructions[PC][0] = (a * 2 << 20) | 0x00061583; // lh a1, a(a2)

  // Increment PC
  instructions[PC][1] = 0x00250513; // addi a0, a0, 2

  // Load immediate into a3
  instructions[PC][2] = (i_upper << 12) | 0x000006b7; // lui a3, i_upper
  instructions[PC][3] = (i_lower << 20) | 0x00068693; // addi a3, a3, i_lower

  // perform addtion
  switch (opcode) {
  case 0:
    instructions[PC][4] = 0x00d585b3; // add a1, a1, a3
    break;
  case 1:
    instructions[PC][4] = 0x40d585b3; // sub a1, a1, a3
    break;
  case 2:
    instructions[PC][4] = 0x00d5f5b3; // and a1, a1, a3
    break;
  case 3:
    instructions[PC][4] = 0x00d5e5b3; // or a1, a1, a3
    break;
  case 4:
    instructions[PC][4] = 0x00d5c5b3; // xor a1, a1, a3
    break;
  case 5:
    instructions[PC][4] = 0x00d595b3; // sll a1, a1, a3
    break;
  case 6:
    instructions[PC][4] = 0x40d5d5b3; // sra a1, a1, a3
    break;
  case 7:
    // use lhu instead of lh
    instructions[PC][0] = (a * 2 << 20) | 0x00065583; // lhu a1, a(a2)
    instructions[PC][4] = 0x00d5d5b3;                 // srl a1, a1, a3
    break;
  }

  instructions[PC][5] = (d * 2 << 7) | 0x00B61023; // sh a1, d(a2)
  instructions[PC][6] = 0x00008067;                // jalr zero, 0(ra)

  return instructions[PC];
}

uint32_t *FdA89(int a, uint16_t i, int d, uint16_t PC, int opcode) {
  uint16_t i_mask = 0x0FFF;
  uint16_t i_upper = (i + 0x800) >> 12;
  uint16_t i_lower = (i & i_mask);

  // Increment PC
  instructions[PC][0] = 0x00250513; // addi a0, a0, 2

  instructions[PC][1] = (a * 2 << 20) | 0x00065683; // lhu a3, a(a2)

  // Load immediate into a3
  instructions[PC][2] = (i_upper << 12) | 0x00000737; // lui a4, i_upper
  instructions[PC][3] = (i_lower << 20) | 0x00070713; // addi a4, a4, i_lower

  // perform addtion
  switch (opcode) {
  case 8:
    instructions[PC][4] = 0x00169693; // slli a3, a3, 1 (a3 *= 2)
    instructions[PC][5] = 0x00d585b3; // add a1, a1, a3 (a1 += a3)
    instructions[PC][6] = 0x00171713; // slli a4, a4, 1 (a4 *= 2)
    instructions[PC][7] = 0x00e585b3; // add a1, a1, a4 (a1 += a4)
    instructions[PC][8] = 0x00059583; // lh a1, 0(a1)
    instructions[PC][9] = (d * 2 << 7) | 0x00B61023; // sh a1, d(a2)
    break;
  case 9:

    instructions[PC][4] = (d * 2 << 20) | 0x00061603; // lh a2, d(a2)
    instructions[PC][5] = 0x00169693;                 // slli a3, a3, 1
    instructions[PC][6] = 0x00d585b3;                 // add a1, a1, a3
    instructions[PC][7] = 0x00171713;                 // slli a4, a4, 1
    instructions[PC][8] = 0x00e585b3;                 // add a1, a1, a4
    instructions[PC][9] = 0x00c59023;                 // sh a2, 0(a1)
    break;
  }

  instructions[PC][10] = 0x00008067; // jalr zero, 0(ra)
  return instructions[PC];
}

uint32_t *Ecab(int a, uint16_t i, int d, uint16_t PC, int c) {
  uint16_t i_mask = 0x0FFF;
  // addi reads the 12-bit immediate as signed (two's complement), so when bit
  // 11 of i is set it subtracts 0x1000 too much; therefore we add 0x800 to i,
  // so if bit 11 is set, it will overflow to bit 12, and it will even out.
  uint16_t i_upper = (i + 0x800) >> 12;
  uint16_t i_lower = (i & i_mask);
  
  // load arguments
  uint32_t load_a = 0x00061583;  // load *regs with unknown offset into a1
  uint32_t load_d = 0x00061683;  // load *regs with unknown offset into a3
  instructions[PC][0] = (a * 2 << 20) | load_a; // lh a1, a(a2)
  instructions[PC][1] = (d * 2 << 20) | load_d; // lh a3, d(a2)

  // evaluate c
  switch (c){
    // CLAUDE was used to generate this switch statement, as we didn't know relative branching worked
    case 0: instructions[PC][2] = 0x00D58663; break; // beq  a1, a3, +12
    case 1: instructions[PC][2] = 0x00D59663; break; // bne
    case 2: instructions[PC][2] = 0x00D5C663; break; // blt
    case 3: instructions[PC][2] = 0x00D5D663; break; // bge
    case 4: instructions[PC][2] = 0x00D5E663; break; // bltu
    case 5: instructions[PC][2] = 0x00D5F663; break; // bgeu
    default: instructions[PC][2] = 0x00000013; break; // no-operation (nop)
  }
  
  // only if c is false, otherwise skipped with +12:
  instructions[PC][3] = 0x00250513; // addi a0, a0, 2
  instructions[PC][4] = 0x00008067; // jalr zero, 0(ra)

  // load argument immediate
  instructions[PC][5] = (i_upper << 12) | 0x00000537; // lui  a0, i_upper
  instructions[PC][6] = (i_lower << 20) | 0x00050513; // addi a0, a0, i_lower
  instructions[PC][7] = 0x00008067; // jalr zero, 0(ra)

  return instructions[PC];
}

uint32_t *FdAA(int a, uint16_t i, int d, uint16_t PC, int opcode) {
  uint16_t i_mask = 0x0FFF;
  uint16_t i_upper = (i + 0x800) >> 12;
  uint16_t i_lower = (i & i_mask);

  // load argument (uint16_t takes two bytes)
  instructions[PC][0] = (a * 2 << 20) | 0x00061583; // lh a1, a(a2)

  instructions[PC][1] = (i_upper << 12) | 0x000006b7; // lui a3, i_upper
  instructions[PC][2] = (i_lower << 20) | 0x00068693; // addi a3, a3, i_lower

  // calculate value of NextPC
  instructions[PC][3] = 0x00d585b3; // add a1, a1, a3
  instructions[PC][4] = 0x00250693; //  addi a3, a0, 2
  instructions[PC][5] = 0x00058513; //  addi a0, a1, 0
  // Store next PC and return
  instructions[PC][6] = (d * 2 << 7) | 0x00d61023; // sh a1, d(a2)
  instructions[PC][7] = 0x00008067;                // jalr zero, 0(ra)
  return instructions[PC];
}

uint32_t *RISCsyscall(void *syscallptr, uint16_t PC) {
  uint32_t addr = (uint32_t)(uintptr_t)syscallptr;
  uint32_t i_mask = 0x00000FFF;
  uint32_t i_upper = (addr + 0x800) >> 12;
  uint32_t i_lower = (addr & i_mask);
  // Increment PC
  instructions[PC][0] = 0x00150513; // addi a0, a0, 1

  instructions[PC][1] = (i_upper << 12) | 0x000006b7; // lui a3, i_upper
  instructions[PC][2] = (i_lower << 20) | 0x00068693; // addi a3, a3, i_lower
  instructions[PC][3] = 0x000680e7;                   // jalr ra, 0(a3)

  instructions[PC][4] = 0x00008067; // jalr zero, 0(ra)

  return instructions[PC];
}

uint16_t translator(uint16_t PC, uint16_t *Mem, uint16_t *Regs) {

  uint16_t IR = Mem[PC];
  uint16_t d = 0xF & (IR >> 8);
  uint16_t a = 0xF & (IR >> 4);
  uint16_t b = 0xF & IR;
  uint16_t c = d;
  uint16_t NextPC = PC + 1;
  switch (IR >> 12) {
  case (0):
    simulators[PC] = (sim_func)dab04(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 1:
    simulators[PC] = (sim_func)dab04(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 2:
    simulators[PC] = (sim_func)dab04(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 3:
    simulators[PC] = (sim_func)dab04(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 4:
    simulators[PC] = (sim_func)dab04(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 5:
    simulators[PC] = (sim_func)dab57(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 6:
    simulators[PC] = (sim_func)dab57(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 7:
    simulators[PC] = (sim_func)dab57(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 8:
    simulators[PC] = (sim_func)dab89(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 9:
    simulators[PC] = (sim_func)dab89(a, b, d, PC, IR >> 12);
    (*simulators[PC])(PC, Mem, Regs);
    break;
  case 0xA:
    syscall();
  case 0xB:
  case 0xC:
    break;
  case 0xD:
    break; // nop
  case 0xE: {
    uint16_t IR2 = Mem[(uint16_t)(PC + 1)];
    simulators[PC] = (sim_func)Ecab(a, IR2, b, PC, c);
    NextPC = (*simulators[PC])(PC, Mem, Regs);
    break;
  }
  case 0xF: {
    uint16_t IR2 = Mem[(uint16_t)(PC + 1)];
    NextPC = PC + 2;
    switch (b) {
    case 0:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 1:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 2:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 3:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 4:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 5:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 6:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 7:
      simulators[PC] = (sim_func)FdA07(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 8:
      simulators[PC] = (sim_func)FdA89(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 9:
      simulators[PC] = (sim_func)FdA89(a, IR2, d, PC, b);
      (*simulators[PC])(PC, Mem, Regs);
      break;
    case 0xA:
      simulators[PC] = (sim_func)FdAA(a, IR2, d, PC, b);
      NextPC = (*simulators[PC])(PC, Mem, Regs);
      break;
    }
  }
  }
  Regs[0] = 0; // r0 is always zero!
  return NextPC;
}
// Called one insn at a time to simulate it.
uint16_t simulate_insn(uint16_t PC, uint16_t *Mem, uint16_t *Regs) {

  uint16_t IR = Mem[PC];
  int d = 0xF & (IR >> 8);
  int a = 0xF & (IR >> 4);
  int b = 0xF & IR;
  int c = d;
  uint16_t NextPC = PC + 1;
  switch (IR >> 12) {
  case 0:
    Regs[d] = Regs[a] + Regs[b];
    break;
  case 1:
    Regs[d] = Regs[a] - Regs[b];
    break;
  case 2:
    Regs[d] = Regs[a] & Regs[b];
    break;
  case 3:
    Regs[d] = Regs[a] | Regs[b];
    break;
  case 4:
    Regs[d] = Regs[a] ^ Regs[b];
    break;
  case 5:
    Regs[d] = Regs[a] << Regs[b];
    break;
  case 6:
    Regs[d] = ((int16_t)Regs[a]) >> Regs[b];
    break;
    ;
  case 7:
    Regs[d] = Regs[a] >> Regs[b];
    break;
  case 8:
    Regs[d] = Mem[Regs[a] + Regs[b]];
    break;
  case 9:
    Mem[Regs[a] + Regs[b]] = Regs[d];
    break;
  case 0xA:
    syscall();
  case 0xB:
  case 0xC:
    break;
  case 0xD:
    break; // nop
  case 0xE:
    NextPC = PC + 2;
    if (eval_condition(c, Regs[a], Regs[b])) {
      uint16_t IR2 = Mem[PC + 1];
      NextPC = IR2;
    }
    break;
  case 0xF: {
    uint16_t IR2 = Mem[PC + 1];
    NextPC = PC + 2;
    switch (b) {
    case 0:
      Regs[d] = Regs[a] + IR2;
      break;
    case 1:
      Regs[d] = Regs[a] - IR2;
      break;
    case 2:
      Regs[d] = Regs[a] & IR2;
      break;
    case 3:
      Regs[d] = Regs[a] | IR2;
      break;
    case 4:
      Regs[d] = Regs[a] ^ IR2;
      break;
    case 5:
      Regs[d] = Regs[a] << IR2;
      break;
    case 6:
      Regs[d] = ((int16_t)Regs[a]) >> IR2;
      break;
    case 7:
      Regs[d] = Regs[a] >> IR2;
      break;
    case 8:
      Regs[d] = Mem[Regs[a] + IR2];
      break;
    case 9:
      Mem[Regs[a] + IR2] = Regs[d];
      break;
    case 0xA:
      if (d)
        Regs[d] = NextPC;
      NextPC = Regs[a] + IR2;
      break;
    }
  }
  }
  Regs[0] = 0; // r0 is always zero!
  return NextPC;
}

// little helper function for conditional jumps
int eval_condition(int condition, uint16_t x, uint16_t y) {
  switch (condition) {
  case 0:
    return x == y;
  case 1:
    return x != y;
  case 2:
    return (int16_t)x < (int16_t)y;
  case 3:
    return (int16_t)x >= (int16_t)y;
  case 4:
    return x < y;
  case 5:
    return x >= y;
  }
  return 0;
}

// Simulator main loop

int initialization_limit = 0;
void simulate(uint16_t *Mem, uint16_t *Regs) {
  uint16_t PC = 0;
  do {
    // initialize any needed part of the 'simulators' table
    while (initialization_limit <= PC) {
      simulators[initialization_limit++] = &translator;
    }
    PC = (*simulators[PC])(PC, Mem, Regs);
    // PrintInt(PC);
    // PrintNL();
  } while (PC); // jumping to 0 terminates...
}

//-------- Syscalls ------------

void syscall() {
  switch (Regs[7]) {
  case 12:
    PrintNL();
    break;
  case 11:
    PrintInt(Regs[2]);
    break;
  case 10:
    PrintString("Exit called\n");
    Exit();
    break;
  default:
    PrintString("Unknown syscall\n");
    Exit();
    break;
  }
}
