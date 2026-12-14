// Tests dab04/dab57/dab89 (opcodes 0-9) against simulate_insn.
// Built by test_dab.sh; includes interpreter.c directly.
#define main interp_main
#include "interpreter.c"
#undef main

static uint16_t seed = 12345;
static uint16_t rnd(void){ seed = seed*25173u + 13849u; return seed; }
static uint16_t RefMem[65536], RefRegs[16];
static int fails[10], total[10];

// Selected by test_dab.sh: -DONLY_FDA or -DONLY_DAB (default: run both)
#ifdef ONLY_FDA
#define RUN_DAB 0
#define RUN_FDA 1
#elif defined(ONLY_DAB)
#define RUN_DAB 1
#define RUN_FDA 0
#else
#define RUN_DAB 1
#define RUN_FDA 1
#endif

static void hex32(uint32_t v){ char b[9]; for(int i=0;i<8;i++){int n=(v>>(28-4*i))&15; b[i]=n<10?'0'+n:'a'+n-10;} b[8]=0; PrintString(b); }
static uint16_t lhprobe[1] = {0x8000};

int main() {
  uint32_t x;
  asm volatile("lh %0, 0(%1)" : "=r"(x) : "r"(&lhprobe[0]));
  PrintString("raw lh of 0x8000 = 0x"); hex32(x);
  PrintString(x == 0xFFFF8000u ? "  (correct)\n" : "  (WRONG, expected 0xffff8000: simulator lh is buggy)\n");

  const char *names[]={"add","sub","and","or","xor","sl","asr","lsr","ld","st"};
  for (int op=0; op<(RUN_DAB ? 10 : 0); op++) {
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
  // ---- FdA: Fda0iiii  (add d,a,i) ----
  if (RUN_FDA) {
    static const uint16_t edge[] = {0,1,0x7FF,0x800,0x801,0xFFF,0x1000,0x1800,0x7FFF,0x8000,0x8800,0xF800,0xFFFF};
    int nedge = sizeof(edge)/sizeof(edge[0]);
    int ftotal = 0, ffail = 0;
    for (int n = 0; n < 600; n++) {
      int d=rnd()%16, a=rnd()%16;
      if (n < 16) d = a = n;
      uint16_t imm = (n < 16*nedge) ? edge[n % nedge] : rnd();
      int pc = 1000 + 2*n;
      uint16_t init[16];
      for (int i=0;i<16;i++) init[i]=rnd();
      init[0]=0;
      for (int pass=0; pass<2; pass++) {
        for (int i=0;i<16;i++) Regs[i]=RefRegs[i]=init[i];
        for (int i=0;i<0x8000;i++) Mem[i]=RefMem[i]=(uint16_t)(i*31+7);
        Mem[pc]=RefMem[pc]=0xF000|(d<<8)|(a<<4)|0; Mem[pc+1]=RefMem[pc+1]=imm;
        uint16_t rn = simulate_insn(pc, RefMem, RefRegs);
        uint16_t gn;
        if (pass==0) { simulators[pc]=&translator; gn = translator(pc, Mem, Regs); }
        else gn = (*simulators[pc])(pc, Mem, Regs);
        // cached FdA code returns a0 = pc+2 like the translator's NextPC
        if (pass==1) rn = pc+2;
        Regs[0]=0;
        int bad = (pass==0 && rn!=gn) || (pass==1 && gn!=pc+2);
        for (int i=0;i<16;i++) if (Regs[i]!=RefRegs[i]) bad=1;
        for (int i=0;i<0x8000;i++) if (Mem[i]!=RefMem[i]) { bad=1; break; }
        ftotal++;
        if (bad && ffail++ < 3) {
          PrintString("FAIL FdA add d="); PrintInt(d); PrintString(" a="); PrintInt(a);
          PrintString(" i="); PrintInt(imm); PrintString(" pass="); PrintInt(pass); PrintNL();
          for (int i=0;i<16;i++) if (Regs[i]!=RefRegs[i]) { PrintString("  r"); PrintInt(i); PrintString(" got "); PrintInt(Regs[i]); PrintString(" exp "); PrintInt(RefRegs[i]); PrintNL(); }
        }
      }
    }
    PrintString("FdA add: "); PrintString(ffail?"FAIL ":"ok   "); PrintInt(ftotal-ffail); PrintString("/"); PrintInt(ftotal); PrintNL();
    fails[0] += ffail;
  }

  int any=0; for(int i=0;i<10;i++) any|=fails[i]!=0;
  PrintString(any ? "RESULT: FAIL\n" : "RESULT: ALL PASS\n");
  terminate(any);
  return 0;
}
