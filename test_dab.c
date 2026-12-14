// Tests dab04/dab57/dab89 (opcodes 0-9) against simulate_insn.
// Built by test_dab.sh; includes interpreter.c directly.
#define main interp_main
#include "interpreter.c"
#undef main

static uint16_t seed = 12345;
static uint16_t rnd(void){ seed = seed*25173u + 13849u; return seed; }
static uint16_t RefMem[65536], RefRegs[16];
static int fails[10], total[10];

static void hex32(uint32_t v){ char b[9]; for(int i=0;i<8;i++){int n=(v>>(28-4*i))&15; b[i]=n<10?'0'+n:'a'+n-10;} b[8]=0; PrintString(b); }
static uint16_t lhprobe[1] = {0x8000};

int main() {
  uint32_t x;
  asm volatile("lh %0, 0(%1)" : "=r"(x) : "r"(&lhprobe[0]));
  PrintString("raw lh of 0x8000 = 0x"); hex32(x);
  PrintString(x == 0xFFFF8000u ? "  (correct)\n" : "  (WRONG, expected 0xffff8000: simulator lh is buggy)\n");

  const char *names[]={"add","sub","and","or","xor","sl","asr","lsr","ld","st"};
  for (int op=0; op<10; op++) {
    for (int n=0; n<400; n++) {
      int d=rnd()%16, a=rnd()%16, b=rnd()%16;
      if (n<16) { d=a=b=n; }
      else if (n<32) { a=b=n-16; }
      else if (n<48) { d=a=n-32; }
      int pc = 100 + n;
      uint16_t IR = (op<<12)|(d<<8)|(a<<4)|b;
      uint16_t init[16];
      for (int i=0;i<16;i++) init[i]=rnd();
      if (op>=5&&op<=7) for(int i=1;i<16;i++) if(rnd()%2) init[i]=rnd()%20;
      if (op>=8) for(int i=1;i<16;i++) init[i]=rnd()%0x4000;
      init[0]=0;
      for (int pass=0; pass<2; pass++) {
        for (int i=0;i<16;i++) Regs[i]=RefRegs[i]=init[i];
        for (int i=0;i<0x8000;i++) Mem[i]=RefMem[i]=(uint16_t)(i*31+7);
        Mem[pc]=RefMem[pc]=IR;
        uint16_t rn = simulate_insn(pc, RefMem, RefRegs);
        uint16_t gn;
        if (pass==0) { simulators[pc]=&translator; gn = translator(pc, Mem, Regs); }
        else gn = (*simulators[pc])(pc, Mem, Regs);
        Regs[0]=0;
        int bad = (rn!=gn);
        for (int i=0;i<16;i++) if (Regs[i]!=RefRegs[i]) bad=1;
        for (int i=0;i<0x8000;i++) if (Mem[i]!=RefMem[i]) { bad=1; break; }
        total[op]++;
        if (bad && fails[op]++ < 2) {
          PrintString("FAIL "); PrintString(names[op]); PrintString(" d="); PrintInt(d);
          PrintString(" a="); PrintInt(a); PrintString(" b="); PrintInt(b);
          PrintString(" pass="); PrintInt(pass); PrintString(" nextpc got "); PrintInt(gn);
          PrintString(" exp "); PrintInt(rn); PrintNL();
          for (int i=0;i<16;i++) if (Regs[i]!=RefRegs[i]) { PrintString("  r"); PrintInt(i); PrintString(" got "); PrintInt(Regs[i]); PrintString(" exp "); PrintInt(RefRegs[i]); PrintNL(); }
        }
      }
    }
    PrintString(names[op]); PrintString(fails[op]?": FAIL ":": ok   "); PrintInt(total[op]-fails[op]); PrintString("/"); PrintInt(total[op]); PrintNL();
  }
  int any=0; for(int i=0;i<10;i++) any|=fails[i]!=0;
  PrintString(any ? "RESULT: FAIL\n" : "RESULT: ALL PASS\n");
  terminate(any);
  return 0;
}
