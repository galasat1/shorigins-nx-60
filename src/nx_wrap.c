// Sua khac biet cua Horizon/libnx bang --wrap
#include <switch.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
/* NX_KHUNG_3012 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
FILE *__real_fopen(const char *p, const char *m);
FILE *__wrap_fopen(const char *p, const char *m) {
    static int bat = -1; if (bat < 0) { const char *e = getenv("NX_DEM"); bat = !(e && *e == '0'); }
    FILE *f = __real_fopen(p, m);
    if (f && bat && m[0] == 'r' && !strchr(m, '+')) setvbuf(f, NULL, _IOFBF, 32768);
    return f;
}
int __wrap_pthread_detach(pthread_t t) { (void)t; return 0; }
char *__real_getcwd(char *b, size_t n);
char *__wrap_getcwd(char *b, size_t n) { // bo "sdmc:" de std::filesystem coi la duong dan tuyet doi
  char *r = __real_getcwd(b, n);
  if (r) {
    char *c = strchr(r, ':');
    if (c && c[1] == '/') memmove(r, c + 1, strlen(c + 1) + 1);
    size_t l = strlen(r);
    if (l > 1 && r[l - 1] == '/') r[l - 1] = 0;
  }
  return r;
}
int __real_rename(const char *a, const char *b);
int __wrap_rename(const char *a, const char *b) {
  int r = __real_rename(a, b);
  if (r != 0) {
    struct stat s;
    if (stat(a, &s) == 0 && stat(b, &s) == 0 && !S_ISDIR(s.st_mode) && unlink(b) == 0) r = __real_rename(a, b);
  }
  return r;
}
#ifdef NX_MAU
Handle nx_ds_h[64]; void *nx_ds_f[64]; static u64 nx_ds_t[64]; u32 nx_ds_n;
void nx_ds_in(void) { // moi luong: % mot nhan
  static u64 t0; const u64 t = armGetSystemTick(); const double d = t0 ? (double)(t - t0) : 0; t0 = t;
  for (u32 i = 0; i < nx_ds_n && i < 64; i++) { u64 v = 0; s32 c = -1, p = 0; u64 m = 0; if (R_FAILED(svcGetInfo(&v, InfoType_ThreadTickCount, nx_ds_h[i], (u64)-1))) continue;
    const double k = d > 0 ? 100.0 * (double)(v - nx_ds_t[i]) / d : 0; nx_ds_t[i] = v; svcGetThreadCoreMask(&c, &m, nx_ds_h[i]); svcGetThreadPriority(&p, nx_ds_h[i]);
    if (k > 1.0) fprintf(stderr, "[nx luong] T%u %5.1f%% nhan %d uu tien %x\n", i, k, c, p); }
}
#endif
/* nhan CPU tien trinh duoc dung: 0x7 hoac 0xF tuy forwarder */
u32 nx_mat_na(void) { static u64 m; if (!m) { svcGetInfo(&m, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0); m &= 0xF; if (!m) m = 7; } return (u32)m; }
Result __real_threadCreate(Thread *t, ThreadFunc f, void *a, void *sm, size_t ss, int prio, int cpu);
Result __wrap_threadCreate(Thread *t, ThreadFunc f, void *a, void *sm, size_t ss, int prio, int cpu) {
  static u32 k = 0;
  if (!sm && ss < 0x100000) ss = 0x100000;      // mac dinh 128 KB qua nho
  if (cpu == -2) cpu = 1 + (__atomic_fetch_add(&k, 1, __ATOMIC_RELAXED) & 1); // core 1, 2; core 0 cho luong chinh
  Result r = __real_threadCreate(t, f, a, sm, ss, prio, cpu);
  if (R_SUCCEEDED(r)) svcSetThreadCoreMask(t->handle, cpu, cpu == 3 ? 8 : nx_mat_na()); // moi nhan duoc cap, uu tien cpu
#ifdef NX_MAU
  if (R_SUCCEEDED(r)) { const u32 i = __atomic_fetch_add(&nx_ds_n, 1, __ATOMIC_RELAXED); if (i < 64) { nx_ds_h[i] = t->handle; nx_ds_f[i] = (void *)f; } }
#endif
  return r;
}
// ---- ghi loi vang ----
alignas(16) u8 __nx_exception_stack[0x8000];
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);
extern char __start__[];
void nxlog_flush(void);
static char vbuf[0x3000]; static volatile int vlan;
static int vhex(int n, const char *t, u64 v) { while (*t) vbuf[n++] = *t++; for (int k = 60; k >= 0; k -= 4) vbuf[n++] = "0123456789abcdef"[(v >> k) & 15]; vbuf[n++] = '\n'; return n; }
static bool vdoc(u64 a) { MemoryInfo mi; u32 pi; return a && !(a & 7) && R_SUCCEEDED(svcQueryMemory(&mi, &pi, a)) && (mi.perm & Perm_R); }
void __libnx_exception_handler(ThreadExceptionDump *c) { /* khong dung malloc / stdio */
  if (__atomic_exchange_n(&vlan, 1, __ATOMIC_SEQ_CST)) return;
  const u64 g = (u64)__start__; int n = 0; u64 v = 0;
  n = vhex(n, "loi=", c->error_desc); n = vhex(n, "goc=", g); n = vhex(n, "pc=+", c->pc.x - g); n = vhex(n, "lr=+", c->lr.x - g); n = vhex(n, "sp=", c->sp.x); n = vhex(n, "far=", c->far.x);
  svcGetInfo(&v, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0); n = vhex(n, "ram dung=", v);
  svcGetInfo(&v, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0); n = vhex(n, "ram tong=", v);
  for (int i = 0; i < 29; i++) n = vhex(n, "x=", c->cpu_gprs[i].x);
  u64 fp = c->fp.x;
  for (int i = 0; i < 60 && vdoc(fp); i++) { u64 *p = (u64 *)fp; n = vhex(n, "bt +", p[1] - g); if (p[0] <= fp) break; fp = p[0]; }
  for (int i = 0; i < 64 && vdoc(c->sp.x + i * 8); i++) n = vhex(n, "st ", *(u64 *)(c->sp.x + i * 8));
  FsFileSystem *fs = fsdevGetDeviceFileSystem("sdmc"); FsFile f; static char ten[FS_MAX_PATH] = "/switch/sho-nx/logs/vang.txt";
  if (fs) { fsFsDeleteFile(fs, ten); fsFsCreateFile(fs, ten, n, 0);
    if (R_SUCCEEDED(fsFsOpenFile(fs, ten, FsOpenMode_Write | FsOpenMode_Append, &f))) { fsFileWrite(&f, 0, vbuf, n, FsWriteOption_Flush); fsFileClose(&f); } }
  svcSleepThread(1500000000ll); /* cho luong ghi log xa not */
}

/* abort / _exit: libnx thoat em (khong co bao cao) -> tu ghi vet goi ham */
static void vet_goi(const char *t) {
  static char b[0x1800]; int n = 0; const u64 g = (u64)__start__; u64 v = 0;
  while (*t) b[n++] = *t++;
  b[n++] = '\n'; n = 0 + n; 
  { static char q[0x1000]; (void)q; }
  u64 fp = (u64)__builtin_frame_address(0); char *d = b + n; int k = 0;
  for (int i = 0; i < 80 && vdoc(fp) && k < 0x1500; i++) { u64 *p = (u64 *)fp; k += snprintf(d + k, 40, "bt +%lx\n", (unsigned long)(p[1] - g)); if (p[0] <= fp) break; fp = p[0]; }
  svcGetInfo(&v, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0); k += snprintf(d + k, 60, "ram dung %lu MB\n", (unsigned long)(v >> 20));
  FsFileSystem *fs = fsdevGetDeviceFileSystem("sdmc"); FsFile f; static char ten[FS_MAX_PATH] = "/switch/sho-nx/logs/abort.txt";
  if (fs) { fsFsDeleteFile(fs, ten); fsFsCreateFile(fs, ten, n + k, 0);
    if (R_SUCCEEDED(fsFsOpenFile(fs, ten, FsOpenMode_Write | FsOpenMode_Append, &f))) { fsFileWrite(&f, 0, b, n + k, FsWriteOption_Flush); fsFileClose(&f); } }
}
void __real__exit(int) __attribute__((noreturn));
void __wrap_abort(void) __attribute__((noreturn));
void __wrap_abort(void) { vet_goi("abort"); nxlog_flush(); svcBreak(BreakReason_Panic, 0, 0); for (;;) svcSleepThread(1000000000ll); }
void __wrap__exit(int c) { vet_goi(c ? "_exit loi" : "_exit 0"); nxlog_flush(); __real__exit(c); }

void __real_svcExitProcess(void) __attribute__((noreturn));
void __wrap_svcExitProcess(void) { vet_goi("svcExitProcess"); nxlog_flush(); __real_svcExitProcess(); }
void __real_exit(int) __attribute__((noreturn));
void __wrap_exit(int c) { vet_goi("exit"); nxlog_flush(); __real_exit(c); }

void __real___nx_exit(Result, LoaderReturnFn) __attribute__((noreturn));
void __wrap___nx_exit(Result r, LoaderReturnFn f) { vet_goi("__nx_exit"); nxlog_flush(); __real___nx_exit(r, f); }
void __real___libnx_exit(int) __attribute__((noreturn));
void __wrap___libnx_exit(int r) { vet_goi("__libnx_exit"); nxlog_flush(); __real___libnx_exit(r); }

/* chua 64 MB cho he thong (hbloader da lay gan het RAM ung dung) */
extern char *fake_heap_start, *fake_heap_end; int nx_heap_mb, nx_heap_kq;
void __libnx_initheap(void) { /* thay ban yeu (weak) cua libnx */
  if (envHasHeapOverride()) { fake_heap_start = (char *)envGetHeapOverrideAddr(); fake_heap_end = fake_heap_start + envGetHeapOverrideSize(); }
  else { u64 tong = 0, dung = 0; void *ad = NULL; svcGetInfo(&tong, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0); svcGetInfo(&dung, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    u64 n = (tong - dung - 0x200000) & ~0x1FFFFFull; if (R_FAILED(svcSetHeapSize(&ad, n))) { n = 0x2000000 * 16; svcSetHeapSize(&ad, n); } fake_heap_start = ad; fake_heap_end = fake_heap_start + n; }
  u64 goc = 0; void *a = NULL; svcGetInfo(&goc, InfoType_HeapRegionAddress, CUR_PROCESS_HANDLE, 0);
  const u64 cuoi = (u64)fake_heap_end, moi = (cuoi - 0x4000000) & ~0x1FFFFFull;
  if (goc && moi > (u64)fake_heap_start + 0x40000000ull) { const Result r = svcSetHeapSize(&a, moi - goc); nx_heap_kq = r; if (R_SUCCEEDED(r)) fake_heap_end = (char *)moi; }
  nx_heap_mb = (int)((fake_heap_end - fake_heap_start) >> 20);
}

// ---- SDL ----
#include <SDL3/SDL.h>
#include <stdlib.h>
const char *__wrap_SDL_GetBasePath(void) { return "/switch/sho-nx/"; }
// NX_BAM="giay:nut:ms,giay:nut:ms" -> tu bam nut (thu may); nut = so SDL_GamepadButton
static struct { float t; int b, ms; } bam[64]; static int nbam = -1;
bool __real_SDL_GetGamepadButton(SDL_Gamepad *g, SDL_GamepadButton b);
bool __wrap_SDL_GetGamepadButton(SDL_Gamepad *g, SDL_GamepadButton b) {
  if (nbam < 0) {
    nbam = 0; const char *e = getenv("NX_BAM");
    while (e && *e && nbam < 64) {
      if (sscanf(e, "%f:%d:%d", &bam[nbam].t, &bam[nbam].b, &bam[nbam].ms) == 3) nbam++;
      e = strchr(e, ','); if (e) e++;
    }
  }
  const SDL_GamepadButton b0 = b; float now = SDL_GetTicks() / 1000.0f;
  for (int i = 0; i < nbam; i++) if (bam[i].b == (int)b && now >= bam[i].t && now < bam[i].t + bam[i].ms / 1000.0f) return true;
  /* nut theo CHU tren Joy-Con (icon game la A B X Y): A = xac nhan */
  switch (b0) { case SDL_GAMEPAD_BUTTON_SOUTH: b = SDL_GAMEPAD_BUTTON_EAST; break; case SDL_GAMEPAD_BUTTON_EAST: b = SDL_GAMEPAD_BUTTON_SOUTH; break;
    case SDL_GAMEPAD_BUTTON_WEST: b = SDL_GAMEPAD_BUTTON_NORTH; break; case SDL_GAMEPAD_BUTTON_NORTH: b = SDL_GAMEPAD_BUTTON_WEST; break; default: break; }
  return __real_SDL_GetGamepadButton(g, b);
}
