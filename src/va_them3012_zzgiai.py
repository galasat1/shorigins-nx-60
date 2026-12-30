# Bo giai vat ly (quai nga): RunRowPrograms 0x2A4DB8 + BestPickSearch 0x2A4648 giu trang thai VU0 suot ca luot, doc scratchpad thang. Tu so voi cach cu 200 lan dau. NX_GIAI=0 tat.
import os
H = os.path.expanduser('~/hoc/sho-native/'); p = H + 'runtime/core/src/lib/ps2_runtime.cpp'; s = open(p, encoding='utf-8').read()
def d(a, b, n=1):
    global s
    assert s.count(a) == n, (s.count(a), a); s = s.replace(a, b)
if 'g_nxVuNhanh' not in s:
    d('void PS2Runtime::executeVU0Microprogram(', 'vu0native::RunFn g_nxVuNhanh[512] = {}; // [pc >> 3], image AR, da khop trinh thong dich\nuint64_t g_nxVuGen = ~0ull; int g_nxVuImg = -1; bool g_nxVuHw = false;\nvoid nxGiaiCai(PS2Runtime &runtime);\nvoid PS2Runtime::executeVU0Microprogram(')
    d('            static vu0native::RunFn nxVuNhanh[64] = {};\n            if (s_n.image == 1 && startPC <= 0x1D0u)', '            auto &nxVuNhanh = g_nxVuNhanh; g_nxVuGen = generation; g_nxVuImg = s_n.image; g_nxVuHw = s_n.hwVf0;\n            if (s_n.image == 1 && (startPC <= 0x1D0u || startPC == 0x4B0u || startPC == 0x4E8u || startPC == 0x520u))')
    d('static void ps2xMap4416Install(PS2Runtime &runtime)\n{\n', 'void nxGiaiCai(PS2Runtime &runtime);\nstatic void ps2xMap4416Install(PS2Runtime &runtime)\n{\n    nxGiaiCai(runtime);\n')
    open(p, 'w', encoding='utf-8').write(s); print('va ps2_runtime giai')
def than(f, ten):
    t = open(H + 'decomp/src/' + f, encoding='utf-8').read(); i = t.index('PS2X_DECOMP('); j = t.index('\n{', i); return t[j + 1:]
R = than('002a4db8_RunRowPrograms_2A4DB8.cpp', ''); B = than('002a4648_BestPickSearch_2A4648.cpp', '')
def e(t, a, b):
    assert t.count(a) == 1, (t.count(a), a); return t.replace(a, b)
R = e(R, '        // one pipeline step: start', '        if constexpr (Nhanh)\n        {\n            if (duN(n)) { hang(rdram, ctx, runtime, word, rows, n); continue; }\n        }\n        // one pipeline step: start')
B = e(B, '    runVU0(0x520);\n', '    if constexpr (!Nhanh) runVU0(0x520);\n')
B = e(B, '    int32_t number = 1;\n', '    int32_t number = 1;\n    if constexpr (Nhanh) { chon(ctx, runtime, count, best, first); goto xong; }\n')
B = e(B, '    // f0 = vf9.x times the sum', 'xong:;\n    // f0 = vf9.x times the sum')
B = e(B, '    const uint32_t paired = (count - 1) & ~1u;\n', '    uint32_t paired; paired = (count - 1) & ~1u;\n')
C = r'''// nx_giai.cpp: SINH RA BOI va_them3012_zzgiai.py. Bo giai vat ly (SolveRowsByPicking 0x2A53C0 goi hai ham nay hang nghin lan khi quai nga):
// moi lan goi mot chuong trinh VU0 truoc day chep ca trang thai VU0 vao ra, doc scratchpad tung chu. O day chep mot lan cho ca luot.
#include "ps2x_decomp.h"
#include "ps2_runtime_macros.h"
#include "../../runtime/core/src/lib/vu0native/vu0_native_core.h"
#include <arm_neon.h>
namespace vu0native { using RunFn = bool (*)(Core &, bool); }
extern vu0native::RunFn g_nxVuNhanh[512]; extern uint64_t g_nxVuGen; extern int g_nxVuImg; extern bool g_nxVuHw;
namespace
{
using vu0native::Core;
Core K; uint64_t luuFpcr;
inline bool dungBo(PS2Runtime *rt) { return g_nxVuImg == 1 && rt->memory().getVU0CodeGeneration() == g_nxVuGen; }
bool duHang(PS2Runtime *rt)
{
    if (!dungBo(rt)) return false;
    static bool du = false;
    if (!du) { for (uint32_t q : {0x0u, 0x10u, 0x48u, 0x80u, 0xB8u, 0xF0u}) if (!g_nxVuNhanh[q >> 3]) return false; du = true; }
    return true;
}
inline bool duN(uint32_t n) { return n >= 3 || (n == 1 && g_nxVuNhanh[0x128 >> 3] && g_nxVuNhanh[0x138 >> 3]) || (n == 2 && g_nxVuNhanh[0x198 >> 3] && g_nxVuNhanh[0x1D0 >> 3]); }
bool duChon(PS2Runtime *rt)
{
    return dungBo(rt) && g_nxVuNhanh[0x4B0 >> 3] && g_nxVuNhanh[0x4E8 >> 3] && g_nxVuNhanh[0x520 >> 3];
}
void mo(R5900Context *ctx, PS2Runtime *rt)
{
    auto &S = K.m_state;
    std::memcpy(S.vf, ctx->vu0_vf, sizeof(S.vf)); S.vf[0][0] = S.vf[0][1] = S.vf[0][2] = 0.0f; S.vf[0][3] = 1.0f;
    for (uint32_t k = 0; k < 16u; ++k) S.vi[k] = static_cast<int16_t>(ctx->vi[k]);
    S.vi[0] = 0; std::memcpy(S.acc, &ctx->vu0_acc, sizeof(S.acc)); S.q = ctx->vu0_q; S.p = ctx->vu0_p; S.i = ctx->vu0_i;
    uint32_t r0; std::memcpy(&r0, &ctx->vu0_r, 4); S.r = 0x3F800000u | (r0 & 0x007FFFFFu);
    S.mac = ctx->vu0_mac_flags; S.clip = ctx->vu0_clip_flags; S.status = ctx->vu0_status; S.top = 0u; S.itop = ctx->vu0_itop;
    K.m_mem = rt->memory().getVU0Data();
    __asm__ volatile("mrs %0, fpcr" : "=r"(luuFpcr));
    if ((luuFpcr & (3ull << 22)) != (3ull << 22)) __asm__ volatile("msr fpcr, %0\n isb" : : "r"(luuFpcr | (3ull << 22)) : "memory");
}
inline void chay(uint32_t pc)
{
    auto &S = K.m_state; S.pc = pc; S.branchPending = false; S.branchTarget = S.branchDelay = 0u; S.vf[0][0] = S.vf[0][1] = S.vf[0][2] = 0.0f; S.vf[0][3] = 1.0f; S.vi[0] = 0;
    K.m_workingClip = S.clip; K.m_viBranchBackupValid = false; g_nxVuNhanh[pc >> 3](K, g_nxVuHw); S.status = static_cast<uint16_t>(S.status);
}
void dong(R5900Context *ctx)
{
    auto &S = K.m_state;
    if ((luuFpcr & (3ull << 22)) != (3ull << 22)) __asm__ volatile("msr fpcr, %0\n isb" : : "r"(luuFpcr) : "memory");
    std::memcpy(ctx->vu0_vf, S.vf, sizeof(S.vf)); ctx->vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    for (uint32_t k = 1; k < 16u; ++k) ctx->vi[k] = static_cast<uint16_t>(S.vi[k]);
    ctx->vi[0] = 0; std::memcpy(&ctx->vu0_acc, S.acc, sizeof(S.acc)); ctx->vu0_q = S.q; ctx->vu0_p = S.p; ctx->vu0_i = S.i;
    ctx->vu0_r = _mm_castsi128_ps(_mm_set1_epi32(static_cast<int32_t>(S.r))); ctx->vu0_mac_flags = S.mac; ctx->vu0_clip_flags = S.clip; ctx->vu0_clip_flags2 = S.clip;
    ctx->vu0_status = static_cast<uint16_t>(S.status); ctx->vu0_pc = S.pc; ctx->vu0_tpc = S.pc; ctx->vu0_vpu_stat = ctx->vu0_vpu_stat & 0xFF00u; ctx->vu0_vpu_stat2 = 0;
}
// phan day chuyen cua RunRowPrograms cho mot muc: word = danh sach chu, rows = cac hang (scratchpad)
void hang(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, uint32_t word, uint32_t rows, uint32_t n)
{
    const uint8_t *sp = ps2GetScratchpadHostPtr(); alignas(16) uint8_t tam[0x60]; const ps2x_decomp::Guest g{rdram, ctx, runtime};
    const bool thang = sp && (rows & 0xF) == 0 && rows >= 0x70000000u && rows - 0x70000000u + n * 0x60ull <= 0x4000u && word >= 0x70000000u && word - 0x70000000u + n * 4ull <= 0x4000u;
    auto chu = [&](uint32_t w) { uint32_t v; if (thang) std::memcpy(&v, sp + (w - 0x70000000u), 4); else v = g.ld32(w); return static_cast<int32_t>(static_cast<int16_t>(v)); };
    auto nap = [&](uint32_t r, int vf) {
        const uint8_t *q = sp + (r - 0x70000000u);
        if (!thang) { for (int k = 0; k < 24; ++k) { const uint32_t v = g.ld32((r & ~0xFu) + 4 * k); std::memcpy(tam + 4 * k, &v, 4); } q = tam; }
        std::memcpy(K.m_state.vf[vf], q, 0x60);
    };
    mo(ctx, runtime); auto &S = K.m_state; uint32_t con = n;
    auto buoc = [&](uint32_t pc, int vf, int vi) { chay(pc); nap(rows, vf); S.vi[vi] = chu(word); word += 4; rows += 0x60; --con; };
    if (con) { S.vi[1] = chu(word); word += 4; --con; if (con) { buoc(0x0, 4, 2); if (con) buoc(0x10, 11, 3); } }
    static const struct { uint32_t pc; int vf, vi; } V[4] = {{0x48, 18, 4}, {0x80, 25, 1}, {0xB8, 4, 2}, {0xF0, 11, 3}};
    for (int c = 0; con; c = (c + 1) & 3) buoc(V[c].pc, V[c].vf, V[c].vi);
    auto duoi = [&](uint32_t dau, int vf, uint32_t a, uint32_t b) { chay(dau); nap(rows, vf); chay(a); if (b != ~0u) chay(b); };
    const int32_t m = static_cast<int32_t>(n);
    if (m == 1) duoi(0x128, 4, 0x138, ~0u);
    else if (m == 2) duoi(0x198, 11, 0x1D0, ~0u);
    else if (m >= 3) switch (m & 3) { case 0: duoi(0x80, 25, 0xB8, 0xF0); break; case 1: duoi(0xB8, 4, 0xF0, 0x48); break; case 2: duoi(0xF0, 11, 0x48, 0x80); break; default: duoi(0x48, 18, 0x80, 0xB8); }
    dong(ctx);
}
void chon(R5900Context *ctx, PS2Runtime *runtime, uint32_t count, int32_t (&best)[2][4], int32_t (&first)[2][4])
{
    mo(ctx, runtime); chay(0x520); auto &S = K.m_state;
    int32x4_t b[2] = {vld1q_s32(best[0]), vld1q_s32(best[1])}, f[2] = {vld1q_s32(first[0]), vld1q_s32(first[1])}; int32_t so = 1;
    auto cham = [&](int t, int vf) { const int32x4_t w = vreinterpretq_s32_f32(vld1q_f32(S.vf[vf])); const uint32x4_t m = vcgtq_s32(w, b[t]); b[t] = vbslq_s32(m, w, b[t]); f[t] = vbslq_s32(m, vdupq_n_s32(so), f[t]); };
    for (uint32_t k = 0, cap = (count - 1) & ~1u; k != cap; k += 2) { chay(0x4E8); cham(0, 3); cham(1, 4); ++so; chay(0x4B0); cham(0, 6); cham(1, 7); ++so; }
    if ((count & 1) == 0) { chay(0x4E8); cham(0, 3); cham(1, 4); ++so; cham(0, 6); cham(1, 7); }
    else { cham(0, 3); cham(1, 4); }
    for (int t = 0; t < 2; ++t) { vst1q_s32(best[t], b[t]); vst1q_s32(first[t], f[t]); }
    dong(ctx);
}
template <bool Nhanh> void chayHang(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
''' + R + '\ntemplate <bool Nhanh> void timChon(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)\n' + B + r'''
using Ham = void (*)(uint8_t *, R5900Context *, PS2Runtime *);
struct Kiem { const char *ten; uint32_t n = 0; bool hong = false; };
// 200 lan dau: chay cach cu, luu ket qua, tra dau vao, chay cach moi, so; lech thi o lai cach cu
void kiem(Kiem &k, Ham cu, Ham moi, uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
{
    static R5900Context vao, ra; static uint8_t dv[4096], dr[4096]; uint8_t *d = rt->memory().getVU0Data();
    vao = *ctx; std::memcpy(dv, d, 4096); cu(rdram, ctx, rt); ra = *ctx; std::memcpy(dr, d, 4096); *ctx = vao; std::memcpy(d, dv, 4096); moi(rdram, ctx, rt);
    const char *lech = std::memcmp(ra.vu0_vf, ctx->vu0_vf, sizeof ra.vu0_vf) ? "vf" : std::memcmp(ra.vi, ctx->vi, sizeof ra.vi) ? "vi" : std::memcmp(&ra.vu0_acc, &ctx->vu0_acc, 16) ? "acc" : std::memcmp(dr, d, 4096) ? "VU0-data"
        : ra.vu0_mac_flags != ctx->vu0_mac_flags ? "mac" : ra.vu0_clip_flags != ctx->vu0_clip_flags ? "clip" : ra.vu0_status != ctx->vu0_status ? "status" : ra.pc != ctx->pc ? "pc" : std::memcmp(ra.f, ctx->f, sizeof ra.f) ? "f" : std::memcmp(ra.r, ctx->r, sizeof ra.r) ? "r" : nullptr;
    if (lech) { k.hong = true; std::fprintf(stderr, "[nx giai] %s LECH %s sau %u lan khop: giu cach cu\n", k.ten, lech, k.n); *ctx = ra; std::memcpy(d, dr, 4096); }
    else if (++k.n == 200) std::fprintf(stderr, "[nx giai] %s khop 200 lan: chay cach nhanh\n", k.ten);
}
Kiem kh{"hang"}, kc{"chon"};
void mocHang(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
{
    if (kh.hong || !duHang(rt)) chayHang<false>(rdram, ctx, rt);
    else if (kh.n < 200) kiem(kh, &chayHang<false>, &chayHang<true>, rdram, ctx, rt);
    else chayHang<true>(rdram, ctx, rt);
}
void mocChon(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
{
    if (kc.hong || !duChon(rt)) timChon<false>(rdram, ctx, rt);
    else if (kc.n < 200) kiem(kc, &timChon<false>, &timChon<true>, rdram, ctx, rt);
    else timChon<true>(rdram, ctx, rt);
}
} // namespace
void nxGiaiCai(PS2Runtime &runtime)
{
    const char *e = std::getenv("NX_GIAI"); const bool bat = !(e && *e == '0');
    const bool a = bat && runtime.replaceFunction(0x2A4DB8u, &mocHang), b = bat && runtime.replaceFunction(0x2A4648u, &mocChon);
    std::fprintf(stderr, "[nx giai] bo giai vat ly: hang %d, chon %d\n", a ? 1 : 0, b ? 1 : 0);
}
'''
q = H + 'decomp/runtime/nx_giai.cpp'
if not os.path.exists(q) or open(q, encoding='utf-8').read() != C: open(q, 'w', encoding='utf-8').write(C); print('ghi nx_giai.cpp')
