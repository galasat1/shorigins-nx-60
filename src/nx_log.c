// Log qua bo nho: game ghi vao RAM, luong rieng ghi xuong the moi 0,7 giay roi DONG file (doc duoc qua FTP khi game dang chay)
#include <switch.h>
#include <sys/iosupport.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (1u << 20)
static char ring[N]; static u32 rd, wr; static Mutex mu; static char path[256]; static Thread th; static bool on; static Mutex fmu;
static char ln[4096]; static u32 nl;
static int l_open(struct _reent *r, void *f, const char *p, int fl, int m) { return 0; }
static int l_close(struct _reent *r, void *f) { return 0; }
static ssize_t l_write(struct _reent *r, void *f, const char *p, size_t n) {
  mutexLock(&mu);
  for (size_t i = 0; i < n && wr - rd < N; i++) ring[wr++ & (N - 1)] = p[i];
  mutexUnlock(&mu);
  return n;
}
static const devoptab_t dev = { .name = "nxlog", .structSize = 0, .open_r = l_open, .close_r = l_close, .write_r = l_write };
void nxlog_flush(void) {
  static char out[65536];
  mutexLock(&fmu);
  FILE *f = NULL;
  for (;;) {
    u32 n = 0;
    mutexLock(&mu);
    while (rd != wr && n < sizeof out) out[n++] = ring[rd++ & (N - 1)];
    mutexUnlock(&mu);
    if (!n) break;
    if (!f && !(f = fopen(path, "a"))) break;
    for (u32 i = 0; i < n; i++) {
      ln[nl++] = out[i];
      if (out[i] == '\n' || nl == sizeof ln) {
        if (!(nl > 13 && !memcmp(ln, "[decomp]   0x", 13))) fwrite(ln, 1, nl, f); // bo danh sach 8.700 ham
        nl = 0;
      }
    }
  }
  if (f) fclose(f);
  mutexUnlock(&fmu);
}
static void chay(void *a) { while (on) { svcSleepThread(700000000ull); nxlog_flush(); } }
void nxlog_start(const char *p) {
  snprintf(path, sizeof path, "%s", p); remove(path); remove("/switch/sho-nx/logs/abort.txt"); remove("/switch/sho-nx/logs/vang.txt");
  AddDevice(&dev); on = true;
  if (R_SUCCEEDED(threadCreate(&th, chay, NULL, NULL, 0x8000, 0x3B, 2))) threadStart(&th);
}
void __real__Exit(int c) __attribute__((noreturn));
void __wrap__Exit(int c) { if (on) nxlog_flush(); __real__Exit(c); }
