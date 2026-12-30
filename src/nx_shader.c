// Bo nho dem ma may shader cho Mesa nouveau 20.1 tren Switch (Erista GM20B): boc nv50_ir_generate_code
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "codegen/nv50_ir_driver.h"
typedef struct nv50_ir_prog_info Info;
typedef struct { uint32_t codePos, libPos, dataPos, count; } RelH;  /* entry 20 B */
typedef struct { void *apply; uint32_t val, pad; } FixE;
typedef struct { uint32_t count, pad; FixE e[]; } FixH;
extern void nx_gm107_interp(void); extern void nx_gm107_selp(void);
typedef struct { char mg[8]; uint32_t szInfo, code, rel, fix, sym; uint32_t kiem; } Dau;
#define TM "/switch/sho-nx/gamedata/shader_nx"
int __real_nv50_ir_generate_code(Info *);
u64 nx_dich_luc; bool nx_boost; int nx_sh_trung, nx_sh_dich; u64 nx_sh_ns;
void nx_boost_bat(void) { nx_dich_luc = armGetSystemTick(); if (!nx_boost) { nx_boost = true; appletSetCpuBoostMode(ApmCpuBoostMode_FastLoad); } }
void nx_boost_khung(void) { if (nx_boost && armTicksToNs(armGetSystemTick() - nx_dich_luc) > 4000000000ull) { nx_boost = false; appletSetCpuBoostMode(ApmCpuBoostMode_Normal); fprintf(stderr, "[shader_nx] tat boost; dem %d trung, %d dich, %.1f s dich\n", nx_sh_trung, nx_sh_dich, nx_sh_ns / 1e9); } }
static void bam(u64 *a, u64 *b, const void *p, size_t n) {
  const u8 *c = p; for (size_t i = 0; i < n; i++) { *a = (*a ^ c[i]) * 0x100000001B3ull; *b = (*b + c[i]) * 0x9E3779B97F4A7C15ull; *b ^= *b >> 29; }
}
static u32 tong(const u8 *p, size_t n) { u32 h = 2166136261u; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; return h; }
int __wrap_nv50_ir_generate_code(Info *f) {
  static int tat = -1; if (tat < 0) { const char *e = getenv("NX_SHADER_TAT"); tat = e && *e == '1'; mkdir(TM, 0777); }
  const bool duoc = !tat && f->bin.sourceRep == PIPE_SHADER_IR_TGSI && f->bin.source && f->target >= 0x110 && f->target < 0x130;
  char ten[96]; u64 a = 0xCBF29CE484222325ull, b = 0x2545F4914F6CDD1Dull;
  if (duoc) {
    const struct tgsi_header *h = f->bin.source; Info k = *f; k.bin.source = NULL; k.assignSlots = NULL; k.driverPriv = NULL;
    bam(&a, &b, &k, sizeof k); bam(&a, &b, f->bin.source, (h->HeaderSize + h->BodySize) * 4u);
    snprintf(ten, sizeof ten, TM "/%016lx%016lx.bin", a, b);
    FILE *t = fopen(ten, "rb"); Dau d; u8 *m = NULL; bool tot = false;
    if (t) {
      fseek(t, 0, SEEK_END); long n = ftell(t); rewind(t);
      if (n > (long)sizeof d && (m = malloc(n)) && fread(m, 1, n, t) == (size_t)n) {
        memcpy(&d, m, sizeof d);
        tot = !memcmp(d.mg, "NXSH001", 8) && d.szInfo == sizeof(Info) && sizeof d + (u64)d.szInfo + d.code + d.rel + d.fix + d.sym == (u64)n && tong(m + sizeof d, n - sizeof d) == d.kiem;
      }
      fclose(t);
    }
    if (tot) {
      const void *src = f->bin.source; void *as = f->assignSlots, *dp = f->driverPriv; const u8 *p = m + sizeof d;
      memcpy(f, p, sizeof *f); p += d.szInfo; f->bin.source = src; f->assignSlots = as; f->driverPriv = dp;
      f->immd.buf = NULL; f->immd.data = NULL; f->immd.type = NULL;
#define LAY(x, n) x = NULL; if (n) { x = malloc(n); memcpy(x, p, n); p += n; }
      LAY(f->bin.code, d.code) LAY(f->bin.relocData, d.rel) LAY(f->bin.fixupData, d.fix) LAY(f->bin.syms, d.sym)
      if (d.fix) { FixH *x = f->bin.fixupData; for (u32 i = 0; i < x->count; i++) x->e[i].apply = x->e[i].apply == (void *)1 ? (void *)nx_gm107_interp : (void *)nx_gm107_selp; }
      free(m); nx_sh_trung++; return 0;
    }
    free(m);
  }
  nx_boost_bat(); const u64 t0 = armGetSystemTick(); const int r = __real_nv50_ir_generate_code(f); const u64 ns = armTicksToNs(armGetSystemTick() - t0);
  nx_dich_luc = armGetSystemTick(); nx_sh_dich++; nx_sh_ns += ns;
  if (ns > 1000000000ull) fprintf(stderr, "[shader_nx] dich 1 shader loai %d: %.1f s, %u byte ma\n", f->type, ns / 1e9, f->bin.codeSize);
  if (r == 0 && duoc) {
    Dau d = { "NXSH001", sizeof(Info), f->bin.code ? f->bin.codeSize : 0, 0, 0, 0, 0 }; bool luu = true;
    if (f->bin.relocData) d.rel = sizeof(RelH) + ((RelH *)f->bin.relocData)->count * 20u;
    FixH *x = f->bin.fixupData; if (x) d.fix = sizeof(FixH) + x->count * sizeof(FixE);
    d.sym = f->bin.syms ? f->bin.numSyms * sizeof(struct nv50_ir_prog_symbol) : 0;
    const size_t n = sizeof(Info) + d.code + d.rel + d.fix + d.sym; u8 *m = malloc(n), *p = m;
    if (m) {
#define GHI(s, l) if (l) { memcpy(p, s, l); p += l; }
      GHI(f, sizeof(Info)) GHI(f->bin.code, d.code) GHI(f->bin.relocData, d.rel)
      if (d.fix) { FixH *y = (FixH *)p; memcpy(y, x, d.fix); for (u32 i = 0; i < x->count; i++) { if (x->e[i].apply == (void *)nx_gm107_interp) y->e[i].apply = (void *)1; else if (x->e[i].apply == (void *)nx_gm107_selp) y->e[i].apply = (void *)2; else luu = false; } p += d.fix; }
      GHI(f->bin.syms, d.sym)
      d.kiem = tong(m, n);
      if (luu) { char tm[104]; snprintf(tm, sizeof tm, "%s.moi", ten); FILE *t = fopen(tm, "wb"); if (t) { bool ok = fwrite(&d, 1, sizeof d, t) == sizeof d && fwrite(m, 1, n, t) == n; ok = fclose(t) == 0 && ok; if (ok) rename(tm, ten); else remove(tm); } }
      free(m);
    }
  }
  return r;
}
