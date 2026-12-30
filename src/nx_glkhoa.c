// Khoa chung cho moi loi goi GL / EGL (xem nx_glkhoa.S). NX_GLKHOA=0 trong env.txt: tat
#include <switch.h>
#include <stdlib.h>
#include <stdio.h>
extern char nx_gl_o[]; extern unsigned _glapi_get_dispatch_table_size(void); extern int _glapi_get_proc_offset(const char *);
static RMutex kh; static __thread void **goc; static __thread u64 lr_[32]; static __thread u8 co_[32]; static __thread int sau;
static void *bang[2600]; static int n_, bat = -1; static u8 tudo[2600]; static __thread bool chinh; static bool co_chinh;
u64 nx_gl_cho_ns; u32 nx_gl_lan, nx_gl_dung;
static inline void khoa(void) { if (!rmutexTryLock(&kh)) { const u64 t = armGetSystemTick(); rmutexLock(&kh); nx_gl_cho_ns += armTicksToNs(armGetSystemTick() - t); nx_gl_dung++; } nx_gl_lan++; }
void *nx_gl_vao(u64 i, u64 lr) { const bool k = chinh || !tudo[i]; if (k) khoa(); lr_[sau] = lr; co_[sau++] = k; return goc[i]; }
u64 nx_gl_ra(void) { const u64 r = lr_[--sau]; if (co_[sau]) rmutexUnlock(&kh); return r; }
void __real__glapi_set_dispatch(void *);
void __wrap__glapi_set_dispatch(void *t) {
  if (bat < 0) {
    const char *e = getenv("NX_GLKHOA"); n_ = (int)_glapi_get_dispatch_table_size();
    for (int i = 0; i < n_ && i < 2600; i++) bang[i] = nx_gl_o + i * 8;
    static const char *td[] = { "glCompileShader", "glLinkProgram", "glProgramBinary", "glShaderSource", "glGetProgramBinary" };
    for (unsigned i = 0; i < 5; i++) { int o = _glapi_get_proc_offset(td[i]); if (o >= 0 && o < 2600) tudo[o] = 1; }
    bat = !(e && *e == '0') && n_ <= 2600; fprintf(stderr, "[gl khoa] %s, %d ham\n", bat ? "BAT" : "tat", n_);
  }
  if (!t || !bat || t == (void *)bang) { __real__glapi_set_dispatch(t); return; }
  if (!co_chinh) { co_chinh = true; chinh = true; }
  goc = t; __real__glapi_set_dispatch(bang);
}
#include <EGL/egl.h>
#define BOC(kieu, ten, khai, goi) kieu __real_##ten khai; kieu __wrap_##ten khai { khoa(); kieu r = __real_##ten goi; rmutexUnlock(&kh); return r; }
BOC(EGLBoolean, eglSwapBuffers, (EGLDisplay d, EGLSurface s), (d, s))
void nx_luubin_bat(void); EGLBoolean __real_eglMakeCurrent(EGLDisplay d, EGLSurface a, EGLSurface b, EGLContext c);
EGLBoolean __wrap_eglMakeCurrent(EGLDisplay d, EGLSurface a, EGLSurface b, EGLContext c) { khoa(); EGLBoolean r = __real_eglMakeCurrent(d, a, b, c); if (r && c) nx_luubin_bat(); rmutexUnlock(&kh); return r; }
static void quen(EGLContext c);
EGLBoolean __real_eglDestroyContext(EGLDisplay d, EGLContext c);
EGLBoolean __wrap_eglDestroyContext(EGLDisplay d, EGLContext c) { khoa(); quen(c); EGLBoolean r = __real_eglDestroyContext(d, c); rmutexUnlock(&kh); return r; }
BOC(EGLBoolean, eglDestroySurface, (EGLDisplay d, EGLSurface c), (d, c))
// egl_switch.c cua devkitPro bo qua share_context (truyen NULL cho create_context) -> tu truyen
#include "pipe/p_format.h"
#include "state_tracker/st_api.h"
static struct st_api api_; static struct st_context_iface *(*tao_goc)(struct st_api *, struct st_manager *, const struct st_context_attribs *, enum st_context_error *, struct st_context_iface *);
static struct st_context_iface *chung_, *moi_; static struct { EGLContext c; struct st_context_iface *s; } bc[16];
static struct st_context_iface *tao(struct st_api *a, struct st_manager *m, const struct st_context_attribs *t, enum st_context_error *e, struct st_context_iface *s) { moi_ = tao_goc(a, m, t, e, s ? s : chung_); return moi_; }
struct st_api *__real_st_gl_api_create(void);
struct st_api *__wrap_st_gl_api_create(void) { struct st_api *g = __real_st_gl_api_create(); api_ = *g; tao_goc = g->create_context; api_.create_context = tao; return &api_; }
EGLContext __real_eglCreateContext(EGLDisplay d, EGLConfig c, EGLContext s, const EGLint *a);
EGLContext __wrap_eglCreateContext(EGLDisplay d, EGLConfig c, EGLContext s, const EGLint *a) {
  khoa(); chung_ = NULL; moi_ = NULL;
  for (int i = 0; s && i < 16; i++) if (bc[i].c == s) chung_ = bc[i].s;
  EGLContext r = __real_eglCreateContext(d, c, s, a);
  if (r) for (int i = 0; i < 16; i++) if (!bc[i].c) { bc[i].c = r; bc[i].s = moi_; break; }
  fprintf(stderr, "[egl] context %p st %p chia se %p\n", r, (void *)moi_, (void *)chung_);
  chung_ = NULL; rmutexUnlock(&kh); return r;
}
static void quen(EGLContext c) { for (int i = 0; i < 16; i++) if (bc[i].c == c) { bc[i].c = NULL; bc[i].s = NULL; } }
