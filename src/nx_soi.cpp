// Soi GPU: NX_SOI=1 trong env.txt -> moi 10 giay in loi GL, diem anh khung cuoi va trung binh cac texture lon
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
typedef unsigned U; typedef unsigned char B;
#define P(r, n, a) static r (*n) a = reinterpret_cast<r (*) a>(SDL_GL_GetProcAddress(#n))
static void tbloi(U, U type, U id, U sev, int, const char *m, const void *) { static int k = 0; if (sev != 0x826B && k < 60) { ++k; std::fprintf(stderr, "[soi] GL %x %x: %.300s\n", type, id, m); } }
void nxSoi()
{
    static int on = -1; static Uint64 cu = 0; static int lan = 0;
    if (on < 0) {
        const char *e = std::getenv("NX_SOI"); on = e && *e == '1';
        if (on) { P(void, glDebugMessageCallback, (void (*)(U, U, U, U, int, const char *, const void *), const void *)); P(void, glEnable, (U)); if (glDebugMessageCallback) { glEnable(0x92E0); glEnable(0x8242); glDebugMessageCallback(tbloi, nullptr); } }
    }
    if (!on) return;
    P(U, glGetError, (void));
    static int nl = 0; for (U e; nl < 40 && (e = glGetError()); ++nl) std::fprintf(stderr, "[soi] glGetError %x\n", e);
    const Uint64 t = SDL_GetTicks(); if (t - cu < 10000 || lan > 12) return; cu = t; ++lan;
    P(void, glReadPixels, (int, int, int, int, U, U, void *)); P(void, glGetIntegerv, (U, int *)); P(B, glIsTexture, (U)); P(void, glGetTextureLevelParameteriv, (U, int, U, int *));
    P(void, glGetTextureImage, (U, int, U, U, int, void *)); P(void, glBindFramebuffer, (U, U)); P(void, glGetTextureParameteriv, (U, U, int *)); P(void, glPixelStorei, (U, int)); P(void, glBindBuffer, (U, U)); P(void, glReadBuffer, (U));
    int rf = 0, pb = 0, vp[4]; glGetIntegerv(0x8CAA, &rf); glGetIntegerv(0x88ED, &pb); glGetIntegerv(0x0BA2, vp);
    glBindFramebuffer(0x8CA8, 0); glBindBuffer(0x88EB, 0);
    std::fprintf(stderr, "[soi] lan %d fb doc %d viewport %d %d %d %d khung cuoi:", lan, rf, vp[0], vp[1], vp[2], vp[3]);
    for (int i = 1; i < 6; ++i) { B p[4] = {}; glReadPixels(1280 * i / 6, 360, 1, 1, 0x1908, 0x1401, p); std::fprintf(stderr, " %d,%d,%d,%d", p[0], p[1], p[2], p[3]); }
    std::fprintf(stderr, "\n"); glBindFramebuffer(0x8CA8, rf);
    std::vector<B> b;
    for (U id = 1; id < 600; ++id) {
        if (!glIsTexture(id)) continue;
        int tg = 0, w = 0, h = 0, f = 0; glGetTextureParameteriv(id, 0x1006, &tg); if (tg != 0x0DE1) continue;
        glGetTextureLevelParameteriv(id, 0, 0x1000, &w); glGetTextureLevelParameteriv(id, 0, 0x1001, &h); glGetTextureLevelParameteriv(id, 0, 0x1003, &f);
        if (w < 200 || h < 100 || w > 2048 || h > 2048 || (f >= 0x81A5 && f <= 0x81A7) || f == 0x88F0 || f == 0x8CAC || f == 0x8CAD) continue;
        b.assign(size_t(w) * h * 4, 0); glGetTextureImage(id, 0, 0x1908, 0x1401, int(b.size()), b.data());
        unsigned long long s[4] = {}; for (size_t i = 0; i < b.size(); i += 4) for (int c = 0; c < 4; ++c) s[c] += b[i + c];
        const double n = double(w) * h; std::fprintf(stderr, "[soi]  tex %u %dx%d fmt %x tb %.1f %.1f %.1f a %.1f\n", id, w, h, f, s[0] / n, s[1] / n, s[2] / n, s[3] / n);
    }
    glBindBuffer(0x88EB, pb);
}
