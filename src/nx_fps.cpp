#include <cstring>
// Status Monitor + LSFG: khung THAT = luot khung cua game (0x22E120), khung them = LSFG sinh, hoac khung port tu chen (7662)
#include <switch.h>
#include <SDL3/SDL.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
extern std::atomic<uint64_t> g_nxLuot; // ps2_runtime.cpp
std::atomic<uint64_t> g_nxTrao{0};    // canh 3D moi da giao cho cua so (ps2x_librw_bridge.cpp)
#ifdef NX_MAU
extern "C" void nx_ds_in(void);
#endif
extern "C" void cf_overlay_beat(uint32_t w, uint32_t h);
extern "C" double nx_dh[8], nx_ngoai;
extern "C" int nx_lsfg_swap(SDL_Window *w, int rong, int cao, int muon);
static std::atomic<unsigned long long> g_them{0};
static std::atomic<unsigned> g_ln[5];
extern "C" double nx_gpu_canh;
extern std::atomic<int> g_pacing7656; // ps2_runtime.cpp: 1 = 60 khung that (nhip PSP), 0 = 30
static std::atomic<unsigned long long> g_cpuTong26{0}; static std::atomic<unsigned> g_cpuSo26{0}, g_cpuNang26{0};
static std::atomic<unsigned> g_cpuUs{0};  // us CPU that cua luong game moi luot, trung binh truot
static int nxTu60(uint64_t t, uint64_t f, bool that) // luong cua so, moi khung that. Tra 1 = dang o nhip 60
{
    static const int s = [] { const char *e = std::getenv("NX_TU60"); return e ? std::atoi(e) : 0; }();
    static int che = 0, n = 0, tre = 0; static uint64_t truoc = 0, du0 = 0, nghi = 0, vao = 0, log0 = 0; static double phat = 10;
    static unsigned lanVao = 0, lanRa = 0; static double s60 = 0;
    if (s == 0) return 0;
    if (g_pacing7656.load(std::memory_order_relaxed) < 0) return 0; // game chua chay
    const double kc = truoc ? double(t - truoc) * 1e3 / double(f) : 0; truoc = t;
    const double gpu = nx_gpu_canh, cpu = g_cpuUs.load(std::memory_order_relaxed) * 1e-3;
    if (s == 2) { if (!che) { che = 1; g_pacing7656.store(1); } }
    else if (!che)
    {
        const bool du = that && gpu > 0.5 && gpu < 11.5 && cpu > 0.5 && cpu < 12.5 && kc < 45;
        if (!du) du0 = 0;
        else if (!du0) du0 = t;
        else if (t - du0 > 3 * f && t > nghi) { che = 1; n = tre = 0; vao = t; lanVao++; g_pacing7656.store(1); }
    }
    else
    {
        ++n; if (kc > 25) ++tre;
        if (kc < 100) s60 += kc * 1e-3;
        const bool hong = tre >= 8 || gpu > 15.5;
        if (n > 20 && hong)
        {
            che = 0; du0 = 0; lanRa++; g_pacing7656.store(0);
            if (t - vao > 60 * f) phat = 10; else phat = phat < 120 ? phat * 2 : 160;
            nghi = t + uint64_t(phat * double(f));
        }
        else if (n >= 120) { n = 21; tre = 0; }
    }
    if (t - log0 > 10 * f)
    {
        std::fprintf(stderr, "[nx tu60] dang %s | GPU canh %.1f ms, CPU luong game %.1f ms/luot | 10 s qua: %.1f s o nhip 60, vao %u ra %u, cho %.0f s\n",
            che ? "60 that" : "30 x2", gpu, cpu, s60, lanVao, lanRa, nghi > t ? double(nghi - t) / double(f) : 0.0);
        log0 = t; s60 = 0; lanVao = lanRa = 0;
    }
    return che;
}
#ifdef NX_MAU
extern "C" void nx_lay_mau_toi(void);
#endif
// mau luong
void nxNhipLuot() // luong game: khoang cach giua hai luot, tinh theo nhip 16,7 ms
{
    
#ifdef NX_MAU
    nx_lay_mau_toi();
#endif
    static uint64_t cp = 0; uint64_t c = 0; svcGetInfo(&c, InfoType_ThreadTickCount, CUR_THREAD_HANDLE, (uint64_t)-1);
    if (cp && c > cp) { g_cpuTong26.fetch_add((c - cp) * 10 / 192, std::memory_order_relaxed); g_cpuSo26.fetch_add(1, std::memory_order_relaxed); if (c - cp > 595200) g_cpuNang26.fetch_add(1, std::memory_order_relaxed); const double us = double(c - cp) / 19.2, cu = g_cpuUs.load(std::memory_order_relaxed); if (us < 200000) g_cpuUs.store(unsigned(cu + (us - cu) * 0.06), std::memory_order_relaxed); }
    cp = c;
    static uint64_t t0 = 0; const uint64_t t = armGetSystemTick(); const double k = double(t - t0) * 60.0 / double(armGetSystemTickFreq()); t0 = t;
    g_ln[k < 1.5 ? 0 : k < 2.5 ? 1 : k < 3.5 ? 2 : k < 5.5 ? 3 : 4].fetch_add(1, std::memory_order_relaxed);
}
extern "C" unsigned long long lsw_extra_presented(void) { return g_them.load(std::memory_order_relaxed); }
static void bao(uint32_t w, uint32_t h, bool moi, int them)
{
    static uint64_t n = 0, that = 0, t0 = armGetSystemTick();
    if (moi) { cf_overlay_beat(w, h); that++; n++; }
    if (them) { g_them.fetch_add(them, std::memory_order_relaxed); n += them; }
    const uint64_t t = armGetSystemTick(), f = armGetSystemTickFreq();
    if (t - t0 > 10 * f)
    {
        const double d = double(t - t0) / double(f);
        std::fprintf(stderr, "[nx] man hinh: %.1f khung that + %.1f khung chen = %.1f hinh/s\n", that / d, (n - that) / d, n / d);
        std::fprintf(stderr, "[nx] nhip hien: luot game theo nhip 16,7 ms: <1,5:%u 2:%u 3:%u 4-5:%u hon:%u\n",
            g_ln[0].exchange(0), g_ln[1].exchange(0), g_ln[2].exchange(0), g_ln[3].exchange(0), g_ln[4].exchange(0));
#ifdef NX_MAU
        nx_ds_in();
#endif
        { const unsigned so = g_cpuSo26.exchange(0); const unsigned long long tg = g_cpuTong26.exchange(0); std::fprintf(stderr, "[nx cpu] luong game %.1f ms/luot (%u luot, %u luot > 31 ms)\n", so ? double(tg) * 1e-3 / so : 0.0, so, g_cpuNang26.exchange(0)); }
        n = that = 0; t0 = t;
    }
}
void nxHien(SDL_Window *w) // thay SDL_GL_SwapWindow (ps2x_app_sdl3.cpp)
{
    static const bool lsfg = [] { const char *e = std::getenv("NX_LSFG"); return !(e && *e == '0'); }();
    static uint64_t luot = 0, tick = 0;
    const uint64_t f = armGetSystemTickFreq();
    uint64_t l = g_nxLuot.load(std::memory_order_acquire), t = armGetSystemTick();
    const bool moi = l != luot;
    static uint64_t ra = 0;
    if (ra) nx_ngoai += double(t - ra) / double(f);
    if (!lsfg)
    {
        SDL_GL_SwapWindow(w);
        const bool k = moi || t - tick > f / 4; // (dang nap: van bao con song)
        if (k) { luot = l; tick = t; }
        bao(1280, 720, k, k ? 0 : 1);
        return;
    }
    // LSFG: luot dang ve duoc ghi luc BAT DAU ve (cuoi ham nay), khong phai luc hien: game co the da sang luot moi khi dang ve
    static uint64_t ve = 0, tl = 0, trao = 0;
    (void)moi;
    const bool moiVe = ve != luot;
    const uint64_t vao0 = armGetSystemTick();
    const int o60 = nxTu60(vao0, f, moiVe);
    const int them = nx_lsfg_swap(w, 1280, 720, moiVe && !o60);
    luot = ve; tick = armGetSystemTick();
    bao(1280, 720, true, them);
    const uint64_t vao = armGetSystemTick();
    uint64_t thay = 0;
    for (;;) // cho luot moi VA canh 3D cua luot do duoc giao (menu, phim khong co 3D: doi them 8 ms)
    {
        const uint64_t n = armGetSystemTick();
        if (n - vao > f / 15)
            break;
        if (!thay && g_nxLuot.load(std::memory_order_acquire) != luot)
            thay = n;
        if (thay && (g_nxTrao.load(std::memory_order_acquire) != trao || n - thay > f / 125))
            break;
        svcSleepThread(300000);
    }
    ve = g_nxLuot.load(std::memory_order_acquire);
    trao = g_nxTrao.load(std::memory_order_acquire);
    ra = armGetSystemTick();
    nx_dh[6] += double(ra - vao) / double(f);
    (void)tl; (void)vao0;
}
