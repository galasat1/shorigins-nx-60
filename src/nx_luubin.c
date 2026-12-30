// Mesa 20.1 devkitPro: co san code luu chuong trinh da dich (glGetProgramBinary) nhung bi tat: chu ky driver la ham rong,
// so dinh dang = 0 -> moi lan mo game dich lai het. Vi tri co lay tu ma may _mesa_GetProgramBinary (0x1130C), tu kiem bang glGet. NX_LUUBIN=0: tat
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
extern void *_glapi_get_context(void); extern void (*eglGetProcAddress(const char *))(void);
void __wrap_st_get_program_binary_driver_sha1(void *ctx, uint8_t *sha1) { (void)ctx; memcpy(sha1, "nx-mesa20.1-gm20b-01", 20); }
void nx_luubin_bat(void) {
  static int tat = -1; if (tat < 0) { const char *e = getenv("NX_LUUBIN"); tat = e && *e == '0'; }
  char *c = _glapi_get_context(); if (tat || !c) return;
  static void (*glGetIntegerv)(unsigned, int *); if (!glGetIntegerv) glGetIntegerv = (void (*)(unsigned, int *))eglGetProcAddress("glGetIntegerv"); if (!glGetIntegerv) return;
  unsigned *o = (unsigned *)(c + 0x1130C); int n = -1; glGetIntegerv(0x87FE, &n);  /* GL_NUM_PROGRAM_BINARY_FORMATS */
  if (n == 1 && *o == 1) return;
  if (n != 0 || *o != 0) { fprintf(stderr, "[luubin] la: glGet %d, o %u: khong dung\n", n, *o); tat = 1; return; }
  *o = 1; glGetIntegerv(0x87FE, &n); if (n != 1) { *o = 0; tat = 1; }
  fprintf(stderr, "[luubin] ctx %p: dinh dang 0 -> %d %s\n", (void *)c, n, n == 1 ? "BAT" : "SAI VI TRI, tra lai");
}

// chuong trinh rieng cua game (port 7608 loai 0): doc / ghi gs_shaders/nx0_<khoa>.bin
#define HAM(kieu, ten) static kieu ten; if (!ten) ten = (kieu)eglGetProcAddress(#ten)
typedef void (*F1)(unsigned, unsigned, const void *, int); typedef void (*F2)(unsigned, unsigned, int *); typedef unsigned (*F3)(void); typedef void (*F4)(unsigned); typedef void (*F5)(unsigned, int, int *, unsigned *, void *);
unsigned nx_luubin_doc(unsigned long long k) {
  char t[64]; snprintf(t, sizeof t, "gs_shaders/nx0_%016llx.bin", k); FILE *h = fopen(t, "rb"); if (!h) return 0;
  fseek(h, 0, SEEK_END); long n = ftell(h) - 4; rewind(h); unsigned fm = 0, p = 0; char *d = n > 0 ? malloc(n) : NULL;
  if (d && fread(&fm, 4, 1, h) == 1 && fread(d, 1, n, h) == (size_t)n) {
    HAM(F3, glCreateProgram); HAM(F1, glProgramBinary); HAM(F2, glGetProgramiv); HAM(F4, glDeleteProgram);
    if (glCreateProgram && glProgramBinary && glGetProgramiv && glDeleteProgram) { int ok = 0; p = glCreateProgram(); glProgramBinary(p, fm, d, (int)n); glGetProgramiv(p, 0x8B82, &ok); if (!ok) { glDeleteProgram(p); p = 0; } }
  }
  free(d); fclose(h); return p;
}
void nx_luubin_ghi(unsigned long long k, unsigned p) {
  HAM(F2, glGetProgramiv); HAM(F5, glGetProgramBinary); int n = 0, co = 0; unsigned fm = 0; if (!p || !glGetProgramiv || !glGetProgramBinary) return;
  glGetProgramiv(p, 0x8741, &n); if (n <= 0) return; char *d = malloc(n); if (!d) return; glGetProgramBinary(p, n, &co, &fm, d);
  if (co > 0) { char t[64]; snprintf(t, sizeof t, "gs_shaders/nx0_%016llx.bin", k); FILE *h = fopen(t, "wb"); if (h) { int ok = fwrite(&fm, 4, 1, h) == 1 && fwrite(d, 1, co, h) == (size_t)co; if (fclose(h) || !ok) remove(t); } }
  free(d);
}
