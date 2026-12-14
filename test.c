// Tests the translator against simulate_insn (the reference):
//   0dab-9dab, Fda0iiii (FdA), Ecab, FdaAiiii (jmp), A000 (syscall).
// Built by test.sh; includes interpreter.c directly.
//
// Output of the interpreter's PrintString/PrintInt goes through
// capture_print_string so the syscall test can inspect it.
#define main interp_main
#define print_string capture_print_string
#include "interpreter.c"
#undef print_string
#undef main

void print_string(const char *p); // the real one, from lib.c
static char cap[64];
static int cap_len, capturing;
void capture_print_string(const char *s) {
  if (!capturing) { print_string(s); return; }
  while (*s && cap_len < 63) cap[cap_len++] = *s++;
  cap[cap_len] = 0;
}

static uint16_t seed = 12345;
static uint16_t rnd(void){ seed = seed*25173u + 13849u; return seed; }
static uint16_t RefMem[65536], RefRegs[16];
static int fails[10], total[10];

// Selected by test.sh: -DONLY_DAB / -DONLY_FDA / -DONLY_ECAB / -DONLY_JMP / -DONLY_SYS
// (default: run everything)
#if defined(ONLY_DAB) || defined(ONLY_FDA) || defined(ONLY_ECAB) || defined(ONLY_JMP) || defined(ONLY_SYS)
#define ANY_ONLY 1
#else
#define ANY_ONLY 0
#endif
#if !ANY_ONLY || defined(ONLY_DAB)
#define RUN_DAB 1
#else
#define RUN_DAB 0
#endif
#if !ANY_ONLY || defined(ONLY_FDA)
#define RUN_FDA 1
#else
#define RUN_FDA 0
#endif
#if !ANY_ONLY || defined(ONLY_ECAB)
#define RUN_ECAB 1
#else
#define RUN_ECAB 0
#endif
#if !ANY_ONLY || defined(ONLY_JMP)
#define RUN_JMP 1
#else
#define RUN_JMP 0
#endif
#if !ANY_ONLY || defined(ONLY_SYS)
#define RUN_SYS 1
#else
#define RUN_SYS 0
#endif

static void hex32(uint32_t v){ char b[9]; for(int i=0;i<8;i++){int n=(v>>(28-4*i))&15; b[i]=n<10?'0'+n:'a'+n-10;} b[8]=0; PrintString(b); }
static uint16_t lhprobe[1] = {0x8000};

static int extra_fail;

static const uint16_t edge16[] = {0, 1, 2, 0x00FF, 0x0100, 0x7FFF, 0x8000, 0x8001, 0xFFFE, 0xFFFF};
static const uint16_t imm_edge[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x1000, 0x1800, 0x8000, 0xF800, 0xFFFF};
#define NEDGE 10

static uint16_t pick16(void) { return (rnd() & 1) ? edge16[rnd() % NEDGE] : rnd(); }
static uint16_t pick_imm(int n) { return (n & 1) ? imm_edge[(n / 2) % NEDGE] : rnd(); }

static int regs_equal(void) {
  for (int i = 0; i < 16; i++) if (Regs[i] != RefRegs[i]) return 0;
  return 1;
}
static void print_reg_diff(void) {
  for (int i = 0; i < 16; i++) if (Regs[i] != RefRegs[i]) {
    PrintString("  r"); PrintInt(i); PrintString(" got "); PrintInt(Regs[i]);
    PrintString(" exp "); PrintInt(RefRegs[i]); PrintNL();
  }
}
static void fresh_regs(void) {
  for (int i = 0; i < 16; i++) Regs[i] = RefRegs[i] = rnd();
  Regs[0] = RefRegs[0] = 0;
}
static void report(const char *name, int bad, int total) {
  PrintString(name); PrintString(bad ? ": FAIL " : ": ok   ");
  PrintInt(total - bad); PrintString("/"); PrintInt(total); PrintNL();
  extra_fail |= bad != 0;
}

// Ecab: if (c(a,b)) PC = i  -- conditions 0..5, 6 and 7 are invalid (never taken)
static void test_ecab(void) {
  const char *cn[] = {"Ecab eq", "Ecab ne", "Ecab lt", "Ecab gte", "Ecab ltu", "Ecab gteu",
                      "Ecab c=6 (invalid, never taken)", "Ecab c=7 (invalid, never taken)"};
  for (int c = 0; c < 8; c++) {
    int total = 0, bad_n = 0, taken = 0;
    for (int n = 0; n < 300; n++) {
      int a = rnd() % 16, b = rnd() % 16;
      if (n < 16) a = b = n;
      uint16_t target = pick_imm(n);
      int pc = 3000 + 2 * n;
      for (int pass = 0; pass < 2; pass++) {
        // pass 1 re-runs the cached code with DIFFERENT register values:
        // the branch decision must be re-evaluated every time.
        fresh_regs();
        if (n % 3 == 0) { uint16_t v = pick16(); Regs[a] = RefRegs[a] = v; Regs[b] = RefRegs[b] = v; }
        else { Regs[a] = RefRegs[a] = pick16(); Regs[b] = RefRegs[b] = pick16(); }
        Regs[0] = RefRegs[0] = 0;
        Mem[pc] = RefMem[pc] = 0xE000 | (c << 8) | (a << 4) | b;
        Mem[pc + 1] = RefMem[pc + 1] = target;
        uint16_t rn = simulate_insn(pc, RefMem, RefRegs);
        uint16_t gn;
        if (pass == 0) { simulators[pc] = &translator; gn = translator(pc, Mem, Regs); }
        else gn = (*simulators[pc])(pc, Mem, Regs);
        Regs[0] = 0;
        if (rn != (uint16_t)(pc + 2)) taken++;
        int bad = (rn != gn) || !regs_equal();
        total++;
        if (bad && bad_n++ < 2) {
          PrintString("FAIL "); PrintString(cn[c]); PrintString(" a=r"); PrintInt(a); PrintString(" b=r"); PrintInt(b);
          PrintString(" target="); PrintInt(target); PrintString(" pass="); PrintInt(pass);
          PrintString(" next pc got "); PrintInt(gn); PrintString(" exp "); PrintInt(rn); PrintNL();
          print_reg_diff();
        }
      }
    }
    report(cn[c], bad_n, total);
    if (c < 6 && (taken == 0 || taken == total)) {
      PrintString("  WARNING: test never saw both taken and not taken for "); PrintString(cn[c]); PrintNL();
      extra_fail = 1;
    }
  }
}

// FdaAiiii (jmp d,a,i):  d = nextPC; PC = a+i
static void test_jmp(void) {
  int total = 0, bad_n = 0;
  for (int n = 0; n < 400; n++) {
    int d = rnd() % 16, a = rnd() % 16;
    if (n < 16) d = a = n;        // aliasing d == a
    else if (n < 32) d = 0;       // d = r0: no link register written
    uint16_t imm = pick_imm(n);
    int pc = (n == 33) ? 0xFFFE : 5000 + 2 * n;  // n==33: pc+2 wraps around 16 bits
    for (int pass = 0; pass < 2; pass++) {
      fresh_regs();
      Mem[pc] = RefMem[pc] = 0xF000 | (d << 8) | (a << 4) | 0xA;
      Mem[(uint16_t)(pc + 1)] = RefMem[(uint16_t)(pc + 1)] = imm;
      uint16_t rn = simulate_insn(pc, RefMem, RefRegs);
      RefRegs[0] = 0;
      uint16_t gn;
      if (pass == 0) { simulators[pc] = &translator; gn = translator(pc, Mem, Regs); }
      else gn = (*simulators[pc])(pc, Mem, Regs);
      Regs[0] = 0;
      int bad = (rn != gn) || !regs_equal();
      total++;
      if (bad && bad_n++ < 3) {
        PrintString("FAIL jmp d=r"); PrintInt(d); PrintString(" a=r"); PrintInt(a);
        PrintString(" i="); PrintInt(imm); PrintString(" pass="); PrintInt(pass);
        PrintString(" next pc got "); PrintInt(gn); PrintString(" exp "); PrintInt(rn); PrintNL();
        print_reg_diff();
      }
    }
  }
  report("FdaA jmp", bad_n, total);
}

static void u16_to_dec(uint16_t v, char *out) {
  char tmp[8]; int n = 0;
  if (v == 0) tmp[n++] = '0';
  while (v) { tmp[n++] = '0' + v % 10; v /= 10; }
  for (int i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
  out[n] = 0;
}

// A000 (sys): r7=11 prints r2 as decimal, r7=12 prints a newline.
// r7=10 and unknown numbers call Exit(), which would end the test, so they are not tested.
static void test_sys(void) {
  static const uint16_t r2vals[] = {0, 1, 9, 10, 99, 100, 12345, 0x7FFF, 0x8000, 0xFFFF};
  int total = 0, bad_n = 0;
  for (int k = 0; k < 11; k++) {
    for (int pass = 0; pass < 2; pass++) {
      int pc = 7000 + 2 * k;
      fresh_regs();
      char expect[8];
      if (k < 10) { Regs[7] = RefRegs[7] = 11; Regs[2] = RefRegs[2] = r2vals[k]; u16_to_dec(r2vals[k], expect); }
      else { Regs[7] = RefRegs[7] = 12; expect[0] = '\n'; expect[1] = 0; }
      Mem[pc] = 0xA000;
      cap_len = 0; cap[0] = 0; capturing = 1;
      uint16_t gn;
      if (pass == 0) { simulators[pc] = &translator; gn = translator(pc, Mem, Regs); }
      else gn = (*simulators[pc])(pc, Mem, Regs);
      capturing = 0;
      Regs[0] = 0;
      int same = 1;
      for (int i = 0; ; i++) { if (cap[i] != expect[i]) same = 0; if (!expect[i] || !cap[i]) break; }
      int bad = !same || gn != (uint16_t)(pc + 1) || !regs_equal();
      total++;
      if (bad && bad_n++ < 3) {
        PrintString("FAIL sys r7="); PrintInt(Regs[7]); PrintString(" r2="); PrintInt(Regs[2]);
        PrintString(" pass="); PrintInt(pass); PrintString(" output=\""); PrintString(cap[0] == '\n' ? "\\n" : cap);
        PrintString("\" expected \""); PrintString(expect[0] == '\n' ? "\\n" : expect);
        PrintString("\" next pc got "); PrintInt(gn); PrintString(" exp "); PrintInt(pc + 1); PrintNL();
        print_reg_diff();
      }
    }
  }
  report("sys (print int / newline)", bad_n, total);
  PrintString("sys exit (r7=10) / unknown syscall: not tested (they terminate the program)\n");
}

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
  // ---- FdA: Fda0iiii .. Fda9iiii  (add sub and or xor sl asr lsr ld st with immediate) ----
  if (RUN_FDA) {
    static const uint16_t edge[] = {0,1,2,0x7FF,0x800,0x801,0xFFF,0x1000,0x1800,0x7FFF,0x8000,0x8800,0xF800,0xFFFF};
    static const char *fnames[10] = {"FdA add","FdA sub","FdA and","FdA or","FdA xor","FdA sl","FdA asr","FdA lsr","FdA ld","FdA st"};
    int nedge = sizeof(edge)/sizeof(edge[0]);
    for (int op = 0; op < 10; op++) {
      int ftotal = 0, ffail = 0;
      for (int n = 0; n < 600; n++) {
        int d=rnd()%16, a=rnd()%16;
        if (n < 16) d = a = n;
        uint16_t imm = (n < 16*nedge) ? edge[n % nedge] : rnd();
        if (op == 5 || op == 6 || op == 7) { if (n % 2) imm &= 0x1F; }  // exercise realistic shift amounts too
        int pc = 1000 + 2*n;
        uint16_t init[16];
        for (int i=0;i<16;i++) init[i]=rnd();
        init[0]=0;
        // ld/st: the reference indexes Mem with an un-wrapped int (a+i), so a sum >= 65536
        // reads/writes outside the array. Keep the address in range.
        if (op >= 8 && (uint32_t)init[a] + imm > 0xFFFF) imm %= (0x10000 - init[a]);
        for (int pass=0; pass<2; pass++) {
          for (int i=0;i<16;i++) Regs[i]=RefRegs[i]=init[i];
          for (int i=0;i<0x10000;i++) Mem[i]=RefMem[i]=(uint16_t)(i*31+7);
          Mem[pc]=RefMem[pc]=0xF000|(d<<8)|(a<<4)|op; Mem[pc+1]=RefMem[pc+1]=imm;
          uint16_t rn = simulate_insn(pc, RefMem, RefRegs);
          uint16_t gn;
          if (pass==0) { simulators[pc]=&translator; gn = translator(pc, Mem, Regs); }
          else gn = (*simulators[pc])(pc, Mem, Regs);
          Regs[0]=0;
          // next pc is always pc+2 for FdA 0..9
          int bad = (rn != (uint16_t)(pc+2)) || (gn != (uint16_t)(pc+2));
          for (int i=0;i<16;i++) if (Regs[i]!=RefRegs[i]) bad=1;
          for (int i=0;i<0x10000;i++) if (Mem[i]!=RefMem[i]) { bad=1; break; }
          ftotal++;
          if (bad && ffail++ < 3) {
            PrintString("FAIL "); PrintString(fnames[op]); PrintString(" d="); PrintInt(d); PrintString(" a="); PrintInt(a);
            PrintString(" i="); PrintInt(imm); PrintString(" pass="); PrintInt(pass);
            PrintString(" next pc got "); PrintInt(gn); PrintString(" exp "); PrintInt(rn); PrintNL();
            print_reg_diff();
            for (int i=0;i<0x10000;i++) if (Mem[i]!=RefMem[i]) {
              PrintString("  mem["); PrintInt(i); PrintString("] got "); PrintInt(Mem[i]);
              PrintString(" exp "); PrintInt(RefMem[i]); PrintNL(); break;
            }
          }
        }
      }
      report(fnames[op], ffail, ftotal);
      fails[0] += ffail;
    }
  }

  if (RUN_ECAB) test_ecab();
  if (RUN_JMP) test_jmp();
  if (RUN_SYS) test_sys();

  int any=0; for(int i=0;i<10;i++) any|=fails[i]!=0;
  any |= extra_fail;
  PrintString(any ? "RESULT: FAIL\n" : "RESULT: ALL PASS\n");
  terminate(any);
  return 0;
}
