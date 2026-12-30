/* Ban cho SH Origins (SDL3): chep tu tools/lsfg/ports/sh12/lsfg_sh12.c, 23/12/2026 */
#define LSFG_LOG "/switch/sho-nx/logs/lsfg.log"
#define LSFG_INI1 "/switch/sho-nx/lsfg.ini"
#define LSFG_PORT "sdmc:/switch/sho-nx"
/* LSFG cho SH1 (SilentHillPC) va SH2 (sh2-nx) - Me 22/12/2026. Thay cho SDL_GL_SwapWindow: anh that da ve xong tren FB 0.
 *   sh12_swap(win, w, h, want): want 0 = hien nhu cu (game dang chay nhip 60), 1 = x2, 2 = x2 cho phim 15 fps (gian deu khung).
 * Tu luu/tra moi trang thai GL dung toi, nen renderer cua port khong can biet.
 * LSFG_INI1/LSFG_LOG/LSFG_PORT dat trong CMake. Thieu ini rieng -> sdmc:/config/lsfg/lsfg.ini */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "lsfg_switch.h"

extern void* eglGetProcAddress(const char*);

typedef unsigned int U; typedef int I;
static void (*p_get)(U, I*); static void (*p_geti)(U, U, I*); static void (*p_get64i)(U, U, int64_t*);
static void (*p_sampler)(U, U); static void (*p_storage)(U, I, U, I, I);
static void (*p_blit)(I, I, I, I, I, I, I, I, U, U);
static void (*p_ubase)(U, U, U); static void (*p_urange)(U, U, U, intptr_t, intptr_t); static void (*p_usebuf)(U, U);
static U (*p_err)(void); static const unsigned char* (*p_str)(U);
static void (*p_bindfb)(U, U); static void (*p_fbtex)(U, U, U, U, I); static void (*p_genfb)(I, U*);
static void (*p_gentex)(I, U*); static void (*p_deltex)(I, const U*); static void (*p_bindtex)(U, U);
static void (*p_active)(U); static void (*p_prog)(U); static void (*p_en)(U); static void (*p_dis)(U);
static unsigned char (*p_isen)(U); static void (*p_mask)(unsigned char, unsigned char, unsigned char, unsigned char); static void (*p_ccol)(float, float, float, float);
static void (*p_clear)(U); static void (*p_getb)(U, unsigned char*); static void (*p_getf)(U, float*);
enum { TEX2D = 0x0DE1, TEX0 = 0x84C0, UBO = 0x8A11, RFB = 0x8CA8, DFB = 0x8CA9, COL0 = 0x8CE0, CBIT = 0x4000, NEAR_ = 0x2600, LIN = 0x2601, SCIS = 0x0C11 };

static FILE* lg;
static void say(const char* fmt, ...)
{
    va_list ap;
    if (!lg) lg = fopen(LSFG_LOG, "w");
    if (!lg) return;
    va_start(ap, fmt); vfprintf(lg, fmt, ap); va_end(ap);
    fputc('\n', lg); fflush(lg);
}
static void lsw_say(int level, const char* msg) { say("[lsfg %d] %s", level, msg); }
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

double nx_dh[8]; double nx_ngoai;
double nx_gpu_canh;   /* ms GPU ve canh, trung binh truot */
/* cho o dau trong luc ve (chi luong cua so): [0] lay anh man hinh [1] nouveau_fence_wait [2] nouveau_bo_wait [3] nouveau_bo_map [4] khoa GL */
#include <switch.h>
static __thread int cua_so; static u64 ch_[4]; static u32 cn_[4]; extern u64 nx_gl_cho_ns; static u64 gl0, cpu0;
static u64 tick_cpu(void) { u64 v = 0; svcGetInfo(&v, InfoType_ThreadTickCount, CUR_THREAD_HANDLE, (u64)-1); return v; }
#define BOCT(kieu, ten, khai, goi, k) kieu __real_##ten khai; kieu __wrap_##ten khai { if (!cua_so) return __real_##ten goi; const u64 t = armGetSystemTick(); kieu r = __real_##ten goi; ch_[k] += armGetSystemTick() - t; cn_[k]++; return r; }
/* Luong phu xin anh man hinh truoc: anh chi duoc tra khi GPU xong khung truoc + mot nhip man hinh (HOS chi xoay 3 anh), nen cho
 * luong phu cho trong luc luong cua so ve khung sau (vao nxfb). Moi lan nop anh -> xin san anh ke tiep. */
Result __real_nwindowDequeueBuffer(NWindow* a, s32* b, NvMultiFence* c);
Result __real_nwindowQueueBuffer(NWindow* a, s32 b, const NvMultiFence* c);
static U nxfb;
static Semaphore s_xin, s_co; static Thread th_xin; static NWindow* nw_xin; static int xin_bat, xin_dang; static s32 xin_o; static Result xin_rc;
static void luong_xin(void* x) { (void)x; for (;;) { semaphoreWait(&s_xin); s32 o = -1; xin_rc = __real_nwindowDequeueBuffer(nw_xin, &o, NULL); xin_o = o; semaphoreSignal(&s_co); } }
static void xin_bat_dau(void)
{
    const char* e = getenv("NX_XIN");
    semaphoreInit(&s_xin, 0); semaphoreInit(&s_co, 0);
    if (!(e && *e == '0') && R_SUCCEEDED(threadCreate(&th_xin, luong_xin, NULL, NULL, 0x8000, 0x2B, -2)) && R_SUCCEEDED(threadStart(&th_xin))) xin_bat = 1;
}
Result __wrap_nwindowDequeueBuffer(NWindow* a, s32* b, NvMultiFence* c)
{
    if (!cua_so) return __real_nwindowDequeueBuffer(a, b, c);
    const u64 t = armGetSystemTick(); Result r;
    if (xin_dang) { semaphoreWait(&s_co); xin_dang = 0; } else xin_o = -1;
    if (xin_o >= 0 && nw_xin == a && R_SUCCEEDED(xin_rc) && a->cur_slot == xin_o) { r = xin_rc; if (b) *b = xin_o; if (c) c->num_fences = 0; }
    else r = __real_nwindowDequeueBuffer(a, b, c);
    ch_[0] += armGetSystemTick() - t; cn_[0]++; return r;
}
/* cua so tao lai mat EGL: tra anh da xin san truoc, neu khong lan nop sau bi tu choi (2345-0020) */
Result __real_nwindowReleaseBuffers(NWindow* a);
Result __wrap_nwindowReleaseBuffers(NWindow* a)
{
    if (xin_dang) { semaphoreWait(&s_co); xin_dang = 0; if (R_SUCCEEDED(xin_rc) && xin_o >= 0 && a->cur_slot == xin_o) nwindowCancelBuffer(a, xin_o, NULL); }
    return __real_nwindowReleaseBuffers(a);
}
Result __wrap_nwindowQueueBuffer(NWindow* a, s32 b, const NvMultiFence* c)
{
    /* port dat vsync = 0 (nhip 0): hai anh nop sat nhau thi man hinh bo anh dau = mat khung sinh. LSFG bat buoc nhip 1 */
    if (cua_so && nxfb) a->swap_interval = 1;
    const Result r = __real_nwindowQueueBuffer(a, b, c);
    if (R_SUCCEEDED(r)) lsw_nhip_nop(c);
    if (cua_so && xin_bat && R_SUCCEEDED(r)) { nw_xin = a; xin_dang = 1; semaphoreSignal(&s_xin); }
    return r;
}
struct nouveau_fence; struct pipe_debug_callback; struct nouveau_bo; struct nouveau_client;
BOCT(bool, nouveau_fence_wait, (struct nouveau_fence* a, struct pipe_debug_callback* b), (a, b), 1)
BOCT(int, nouveau_bo_wait, (struct nouveau_bo* a, uint32_t b, struct nouveau_client* c), (a, b, c), 2)
BOCT(int, nouveau_bo_map, (struct nouveau_bo* a, uint32_t b, struct nouveau_client* c), (a, b, c), 3)
static U q_[8][3]; static int qi, qn; static double gpu_a, gpu_b, gpu_c; static int gpu_n; static int cho_dau;
static void (*p_genq)(I, U*); static void (*p_qc)(U, U); static void (*p_qiv)(U, U, U*); static void (*p_q64)(U, U, uint64_t*);
static void moc(int k) { if (p_qc) p_qc(q_[qi][k], 0x8E28); }
#define DAU_VE if (cho_dau && cua_so_fb) { cho_dau = 0; moc(0); }
static void doc_gpu(void)   /* doc vong cu nhat, khong cho */
{
    U co = 0; uint64_t t[3], tr; static uint64_t cuoi;
    if (!p_qc || qn < 8) return;
    p_qiv(q_[qi][2], 0x8867, &co); if (!co) return;
    for (int k = 0; k < 3; k++) p_q64(q_[qi][k], 0x8866, &t[k]);
    if (cuoi && t[0] > cuoi) gpu_c += (t[0] - cuoi) * 1e-6 * 1.6276;
    tr = cuoi > t[0] ? cuoi : t[0]; cuoi = t[2];
    { const double v = (t[1] - tr) * 1e-6 * 1.6276; if (v >= 0 && v < 200) nx_gpu_canh += (v - nx_gpu_canh) * 0.06; }
    gpu_a += (t[1] - tr) * 1e-6 * 1.6276; gpu_b += (t[2] - t[1]) * 1e-6 * 1.6276; /* nouveau tinh theo 31,25 MHz, Tegra X1 dem 19,2 MHz */ gpu_n++;
}
static void xung(const char* luc)
{
    u32 c = 0, m = 0, e = 0; ClkrstSession k; ApmPerformanceMode md = 0; u32 cf = 0;
    if (R_SUCCEEDED(clkrstInitialize())) {
        if (R_SUCCEEDED(clkrstOpenSession(&k, PcvModuleId_CpuBus, 3))) { clkrstGetClockRate(&k, &c); clkrstCloseSession(&k); }
        if (R_SUCCEEDED(clkrstOpenSession(&k, PcvModuleId_GPU, 3))) { clkrstGetClockRate(&k, &m); clkrstCloseSession(&k); }
        if (R_SUCCEEDED(clkrstOpenSession(&k, PcvModuleId_EMC, 3))) { clkrstGetClockRate(&k, &e); clkrstCloseSession(&k); }
        clkrstExit();
    }
    apmGetPerformanceMode(&md); apmGetPerformanceConfiguration(ApmPerformanceMode_Normal, &cf);
    say("[xung] %s: CPU %u GPU %u RAM %u MHz, che do %d, cau hinh cam tay 0x%08x", luc, c / 1000000, m / 1000000, e / 1000000, (int)md, cf);
}
static LswGl* g; static int xung_n; static int nh[4]; static double nh_max;
static int state;   /* 0 chua thu, 1 chay, -1 tat */
static U fb_a, fb_b, real_tex;
static int rw, rh, was_on;
static uint64_t n_real, n_gen, n_skip, n_low;
static double t0, wait_s, last_real, ema;

static int load(void)
{
#define L(v, n) if (!(*(void**)&v = eglGetProcAddress(n))) { say("thieu %s", n); return 0; }
    L(p_get, "glGetIntegerv") L(p_geti, "glGetIntegeri_v") L(p_get64i, "glGetInteger64i_v") L(p_sampler, "glBindSampler")
    L(p_storage, "glTexStorage2D") L(p_blit, "glBlitFramebuffer") L(p_ubase, "glBindBufferBase") L(p_urange, "glBindBufferRange")
    L(p_usebuf, "glBindBuffer") L(p_err, "glGetError") L(p_str, "glGetString") L(p_bindfb, "glBindFramebuffer")
    L(p_fbtex, "glFramebufferTexture2D") L(p_genfb, "glGenFramebuffers") L(p_gentex, "glGenTextures") L(p_deltex, "glDeleteTextures")
    L(p_bindtex, "glBindTexture") L(p_active, "glActiveTexture") L(p_prog, "glUseProgram") L(p_en, "glEnable") L(p_dis, "glDisable")
    p_genq = eglGetProcAddress("glGenQueries"); p_qiv = eglGetProcAddress("glGetQueryObjectuiv"); p_q64 = eglGetProcAddress("glGetQueryObjectui64v"); p_qc = eglGetProcAddress("glQueryCounter");
    if (p_genq && p_qiv && p_q64 && p_qc) p_genq(24, q_[0]); else p_qc = 0;
    L(p_isen, "glIsEnabled") L(p_mask, "glColorMask") L(p_ccol, "glClearColor") L(p_clear, "glClear") L(p_getb, "glGetBooleanv") L(p_getf, "glGetFloatv")
    return 1;
}

#define NU 16
#define NB 8
static struct { I tex[NU], smp[NU], unit, prog, ubo[NB], ub, rfb, dfb, scis; int64_t off[NB], size[NB]; } sv;
static void save(void)
{
    p_get(0x84E0, &sv.unit); p_get(0x8B8D, &sv.prog); p_get(0x8A28, &sv.ub); p_get(0x8CAA, &sv.rfb); p_get(0x8CA6, &sv.dfb);
    sv.scis = p_isen(SCIS);
    for (int i = 0; i < NU; i++) { p_active(TEX0 + i); p_get(0x8069, &sv.tex[i]); p_get(0x8919, &sv.smp[i]); }
    for (int i = 0; i < NB; i++) { p_geti(0x8A28, i, &sv.ubo[i]); p_get64i(0x8A29, i, &sv.off[i]); p_get64i(0x8A2A, i, &sv.size[i]); }
}
static void restore(void)
{
    for (int i = 0; i < NU; i++) { p_active(TEX0 + i); p_bindtex(TEX2D, sv.tex[i]); p_sampler(i, sv.smp[i]); }
    for (int i = 0; i < NB; i++) {
        if (sv.ubo[i] && sv.size[i] > 0) p_urange(UBO, i, sv.ubo[i], sv.off[i], sv.size[i]);
        else p_ubase(UBO, i, sv.ubo[i]);
    }
    p_usebuf(UBO, sv.ub); p_prog(sv.prog); p_active(sv.unit);
    p_bindfb(RFB, sv.rfb); p_bindfb(DFB, sv.dfb);
    if (sv.scis) p_en(SCIS); else p_dis(SCIS);
}

#ifdef LSFG_GLDBG   /* do loi GL cua port: in ten ham gay loi (toi da 12 dong) */
static void dbg_cb(U s, U ty, U id, U sev, I len, const char* m, const void* u) { static int n; (void)s; (void)id; (void)sev; (void)len; (void)u; if (ty == 0x824C && n++ < 12) say("[gl] %s", m); }
static void dbg_on(void)
{
    void (*cb)(void*, const void*) = (void (*)(void*, const void*))eglGetProcAddress("glDebugMessageCallback");
    if (cb) { p_en(0x92E0); p_en(0x8242); cb((void*)dbg_cb, 0); }
}
#endif
static void start(int w, int h)
{
    char err[256] = "";
    double a = now_s();
    t0 = a;
    if (!load()) { state = -1; say("LSFG TAT: thieu ham GL"); return; }
#ifdef LSFG_GLDBG
    dbg_on();
#endif
    lsw_set_log(lsw_say);
    lsw_set_port_folder(LSFG_PORT);
    if (lsw_load_config(LSFG_INI1) != 0) lsw_load_config(NULL);
    say("GL %s / GLSL %s, cua so %dx%d", p_str(0x1F02), p_str(0x8B8C), w, h);
    lsw_set_docked(h > 720);
    save();
    g = lsw_gl_create(w, h, err, sizeof err);
    restore();
    while (p_err()) {}
    state = g ? 1 : -1;
    if (g) say("bo tinh nhip: %d", lsw_nhip_bat());
    if (g) say("LSFG BAT %ux%u (%.1f s)", lsw_gl_width(g), lsw_gl_height(g), now_s() - a);
    else say("LSFG TAT (%.1f s) %s", now_s() - a, err);
    p_genfb(1, &fb_a); p_genfb(1, &fb_b);
    if (g) SDL_GL_SetSwapInterval(1);   /* 2 khung hien lien nhau phai cach nhau 1 nhip man hinh */
    t0 = now_s();
}

static void report(void)
{
    double t = now_s(), d = t - t0;
    if (d < 10) return;
    if (++xung_n % 4 == 0) xung("dang choi");
    say("   nhip: deu %d, cham 1 nhip %d, khung %d, khung nang %d, lau nhat %.0f ms", nh[0], nh[1], nh[2], nh[3], nh_max); nh[0] = nh[1] = nh[2] = nh[3] = 0; nh_max = 0;
    say("[lsfg-dem] %.1f s: khung that %llu (%.1f fps), LSFG hien %llu, bo qua %llu, nhip 60 %llu -> hien thi %.1f fps | ca ham %.1f ms/khung, GL loi 0x%x",
        d, (unsigned long long)n_real, n_real / d, (unsigned long long)n_gen, (unsigned long long)n_skip, (unsigned long long)n_low,
        (n_real + n_gen) / d, wait_s * 1000 / (n_real ? n_real : 1), p_err ? p_err() : 0);
    say("   ms/khung CPU: ve canh %.1f, chep vao %.1f, lsfg %.1f, khung sinh %.1f, swap %.1f, khung that %.1f, swap %.1f, cho game %.1f | GPU canh %.1f lsfg+chep %.1f ranh %.1f (%d)",
        nx_ngoai * 1e3 / (n_real ? n_real : 1), nx_dh[0] * 1e3 / (n_real ? n_real : 1), nx_dh[1] * 1e3 / (n_real ? n_real : 1), nx_dh[2] * 1e3 / (n_real ? n_real : 1), nx_dh[3] * 1e3 / (n_real ? n_real : 1),
        nx_dh[4] * 1e3 / (n_real ? n_real : 1), nx_dh[5] * 1e3 / (n_real ? n_real : 1), nx_dh[6] * 1e3 / (n_real ? n_real : 1), gpu_a / (gpu_n ? gpu_n : 1), gpu_b / (gpu_n ? gpu_n : 1), gpu_c / (gpu_n ? gpu_n : 1), gpu_n);
    { const double m = 1.0 / 19200.0 / (n_real ? n_real : 1); const u64 c = tick_cpu();
      say("   cho ms/khung: lay anh %.1f (%u), fence %.1f (%u), bo_wait %.1f (%u), bo_map %.1f (%u), khoa GL %.1f (moi luong) | CPU that luong cua so %.1f", ch_[0] * m, cn_[0], ch_[1] * m, cn_[1], ch_[2] * m, cn_[2], ch_[3] * m, cn_[3],
          (nx_gl_cho_ns - gl0) * 1e-6 / (n_real ? n_real : 1), (c - cpu0) * m);
      gl0 = nx_gl_cho_ns; cpu0 = c; for (int k = 0; k < 4; k++) ch_[k] = 0, cn_[k] = 0; }
    for (int k = 0; k < 8; k++) nx_dh[k] = 0; nx_ngoai = gpu_a = gpu_b = gpu_c = 0; gpu_n = 0;
    { char b[400] = ""; lsw_nhip_bao(b, sizeof b); say("   %s", b); }
    n_real = n_gen = n_skip = n_low = 0; wait_s = 0; t0 = t;
}

static void swap(SDL_Window* win) { double a = now_s(); SDL_GL_SwapWindow(win); wait_s += now_s() - a; }
/* man hinh Switch tron theo alpha cua khung: khung sinh phai co alpha 1 */
static void alpha1(void)
{
    unsigned char m[4]; float c[4];
    p_getb(0x0C23, m); p_getf(0x0C22, c);
    p_mask(0, 0, 0, 1); p_ccol(0, 0, 0, 1); p_clear(CBIT);
    p_mask(m[0], m[1], m[2], m[3]); p_ccol(c[0], c[1], c[2], c[3]);
}
static void tex_fb(U target, U fb, U tex) { p_bindfb(target, fb); p_fbtex(target, COL0, TEX2D, tex, 0); }

/* Khung hinh cua game ve vao FBO rieng (nxfb) thay cho FB 0: dung toi FB 0 som la phai doi GPU ve xong khung truoc
 * (22 ms moi khung). Moi ham GL cua game lay qua SDL_GL_GetProcAddress -> doi glBindFramebuffer / glGetIntegerv o do. */
static U nxrb, nxtex; static __thread int cua_so_fb;
static void (*p_genrb)(I, U*); static void (*p_bindrb)(U, U); static void (*p_rbst)(U, U, I, I); static void (*p_fbrb)(U, U, U, U); static U (*p_fbst)(U); static void (*p_flush)(void);
static void nx_bind(U t, U f) { DAU_VE p_bindfb(t, !f && cua_so_fb ? nxfb : f); }
static void nx_geti(U k, I* v) { p_get(k, v); if ((k == 0x8CA6 || k == 0x8CAA) && nxfb && *v == (I)nxfb) *v = 0; }
/* day lenh xuong GPU giua chung: khong thi GPU ngoi cho toi khi CPU ve xong ca canh */
static void (*p_de)(U, I, U, const void*); static __thread int n_ve; static int moi_ve = 24;
static void nx_de(U m, I n, U t, const void* o) { DAU_VE p_de(m, n, t, o); if (cua_so_fb && p_flush && ++n_ve >= moi_ve) { n_ve = 0; p_flush(); } }
static void (*p_da)(U, I, I);
static void nx_da(U m, I a, I n) { DAU_VE p_da(m, a, n); if (cua_so_fb && p_flush && ++n_ve >= moi_ve) { n_ve = 0; p_flush(); } }
SDL_FunctionPointer __real_SDL_GL_GetProcAddress(const char* n);
SDL_FunctionPointer __wrap_SDL_GL_GetProcAddress(const char* n)
{
    const char* e = getenv("NX_LSFG");
    if (!(e && *e == '0')) {
        if (!p_bindfb) { *(void**)&p_bindfb = eglGetProcAddress("glBindFramebuffer"); *(void**)&p_get = eglGetProcAddress("glGetIntegerv"); }
        if (p_bindfb && !strcmp(n, "glBindFramebuffer")) return (SDL_FunctionPointer)nx_bind;
        if (!strcmp(n, "glDrawElements")) { const char* f = getenv("NX_DAY"); if (f) moi_ve = atoi(f); if (moi_ve > 0 && (*(void**)&p_de = eglGetProcAddress(n))) return (SDL_FunctionPointer)nx_de; }
        if (moi_ve > 0 && !strcmp(n, "glDrawArrays") && (*(void**)&p_da = eglGetProcAddress(n))) return (SDL_FunctionPointer)nx_da;
        if (p_get && !strcmp(n, "glGetIntegerv")) return (SDL_FunctionPointer)nx_geti;
    }
    return __real_SDL_GL_GetProcAddress(n);
}
static int tao_fb(int w, int h)
{
#define N(v, n) if (!(*(void**)&v = eglGetProcAddress(n))) return 0;
    N(p_genrb, "glGenRenderbuffers") N(p_bindrb, "glBindRenderbuffer") N(p_rbst, "glRenderbufferStorage") N(p_fbrb, "glFramebufferRenderbuffer") N(p_fbst, "glCheckFramebufferStatus") N(p_flush, "glFlush")
    save();
    p_active(TEX0); p_gentex(1, &nxtex); p_bindtex(TEX2D, nxtex); p_storage(TEX2D, 1, 0x8058, w, h);
    p_genrb(1, &nxrb); p_bindrb(0x8D41, nxrb); p_rbst(0x8D41, 0x88F0, w, h); p_bindrb(0x8D41, 0);
    p_genfb(1, &nxfb); p_bindfb(DFB, nxfb); p_fbtex(DFB, COL0, TEX2D, nxtex, 0); p_fbrb(DFB, 0x821A, 0x8D41, nxrb);
    const U k = p_fbst(DFB);
    say("khung rieng %ux%u: 0x%x", w, h, k);
    restore();
    if (k != 0x8CD5) { nxfb = 0; return 0; }
    cua_so_fb = 1;
    p_get(0x8CAA, &sv.rfb); p_get(0x8CA6, &sv.dfb);
    if (!sv.rfb) p_bindfb(RFB, nxfb);
    if (!sv.dfb) p_bindfb(DFB, nxfb);
    return 1;
}
int nx_lsfg_swap(SDL_Window* win, int w, int h, int want)
{
    int gen = 0, chay = 0;
    double t, c0, c1;
    cua_so = 1;
    if (!state && w > 0 && h > 0) {
        start(w, h);
        if (state == 1) { SDL_GL_SwapWindow(win); if (!tao_fb(w, h)) { state = -1; say("LSFG TAT: khong tao duoc khung rieng"); } return 0; }
    }
    { static double tr; const double x = now_s(); if (tr > 0 && want) { const double k = (x - tr) * 1e3; nh[k <= 37 ? 0 : k <= 54 ? 1 : k <= 84 ? 2 : 3]++; if (k > nh_max) nh_max = k; } tr = x; }
    n_real++;
    if (state != 1) { SDL_GL_SwapWindow(win); report(); return 0; }
    t = c0 = now_s();
#define DH(k) c1 = now_s(), nx_dh[k] += c1 - c0, c0 = c1
    /* game khoa 30: luon x2, khong qua lsw_schedule (thinh thoang tu nghi 3 s vi thay nhip lech). Dung > 0,2 s = canh moi: xoa lich su */
    if (!want) { n_low++; if (was_on) { lsw_gl_reset(g); was_on = 0; } }
    else {
        if (was_on && t - last_real > 0.2) { lsw_gl_reset(g); n_skip++; }
        was_on = 1; chay = 2; last_real = t;
    }
    DAU_VE save(); moc(1);
    p_dis(SCIS);
    if (chay) {
        p_bindfb(RFB, nxfb); tex_fb(DFB, fb_b, lsw_gl_input_texture(g));
        p_blit(0, 0, w, h, 0, 0, lsw_gl_width(g), lsw_gl_height(g), CBIT, LIN);
        DH(0);
        { LswPlan p; memset(&p, 0, sizeof p); p.count = 1; p.timestamps[0] = 0.5f; lsw_nhip_tinh(&p); lsw_gl_timestamps(g, p.timestamps, 1); }
        lsw_gl_run(g);
        DH(1);
    }
    p_flush();                                                       /* GPU lam khung nay trong luc CPU cho anh man hinh */
    if (chay == 2 && lsw_gl_ready(g)) {
        tex_fb(RFB, fb_b, lsw_gl_generated_texture(g, 0)); p_bindfb(DFB, 0);
        p_blit(0, 0, lsw_gl_width(g), lsw_gl_height(g), 0, 0, w, h, CBIT, LIN);
        alpha1(); DH(2);
        lsw_nhip_nhan(1, 0);
        SDL_GL_SwapWindow(win); DH(3);                               /* khung sinh */
        gen = 1;
    }
    p_bindfb(RFB, nxfb); p_bindfb(DFB, 0);
    p_blit(0, 0, w, h, 0, 0, w, h, CBIT, NEAR_); moc(2); DH(4);
    lsw_nhip_nhan(0, 0);
    SDL_GL_SwapWindow(win); DH(5);                                   /* khung that */
    wait_s += c1 - t;
    restore(); qi = (qi + 1) & 7; if (qn < 8) qn++; doc_gpu(); cho_dau = 1;
    n_gen += gen;
    { static int dem; if (dem < 120 && ++dem == 120) { xin_bat_dau();
        { extern u32 nx_mat_na(void); say("[nhan] mat na 0x%x", nx_mat_na()); }
        xung("truoc"); const char* e = getenv("NX_APM"); if (!(e && *e == '0')) say("[xung] dat 0x92220008: 0x%x", apmSetPerformanceConfiguration(ApmPerformanceMode_Normal, 0x92220008)); } }
    report();
    return gen;
}
