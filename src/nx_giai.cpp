// nx_giai.cpp: SINH RA BOI va_them3012_zzgiai.py. Bo giai vat ly (SolveRowsByPicking 0x2A53C0 goi hai ham nay hang nghin lan khi quai nga):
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
{
    using namespace ps2x_decomp;
    const Guest g{rdram, ctx, runtime};
    const uint32_t a = arg(ctx, 0), keys2 = arg(ctx, 1), counts = arg(ctx, 2), blocks = arg(ctx, 3);
    const uint32_t indices = arg(ctx, 4), keys = arg(ctx, 5), slot = arg(ctx, 6), lane = arg(ctx, 7);
    const float scale = ctx->f[12];
    const Frame frame(ctx, 0x1B0);
    auto at = [&](uint32_t o) { return frame.at(o); };
    // the copies: a +0x00, keys2 +0x10, counts +0x20, blocks +0x30 (20 bytes), indices +0x50, keys +0x60
    auto copy12 = [&](uint32_t to, uint32_t from) {
        g.st64(at(to), g.ldu64(from));
        g.st32(at(to + 8), g.ld32(from + 8));
    };
    copy12(0x00, a);
    copy12(0x10, keys2);
    copy12(0x20, counts);
    g.st64(at(0x30), g.ldu64(blocks));
    g.st64(at(0x38), g.ldu64(blocks + 8));
    g.st32(at(0x40), g.ld32(blocks + 0x10));
    copy12(0x50, indices);
    copy12(0x60, keys);
    const uint32_t SCRATCH = 0x70000000u;
    auto start = [&](uint32_t block) { return g.ld32(at(0x30) + 4 * block); }; // block -1 reads the word before
    // the last block whose start is <= *key (the key read again at each step), or -1
    auto findBlock = [&](auto key) {
        uint32_t block = g.ld32(at(0x40)) - 1;
        while (block != 0xFFFFFFFFu && static_cast<int32_t>(key()) < static_cast<int32_t>(start(block)))
            --block;
        return block;
    };
    auto quad = [&](uint32_t p) {
        p &= ~0xFu;
        return _mm_castsi128_ps(_mm_setr_epi32(static_cast<int>(g.ld32(p)), static_cast<int>(g.ld32(p + 4)),
                                               static_cast<int>(g.ld32(p + 8)), static_cast<int>(g.ld32(p + 12))));
    };
    auto runVU0 = [&](uint32_t program) {
        ctx->vu0_tpc = program;
        runtime->executeVU0Microprogram(rdram, ctx, program);
    };
    auto loadRow = [&](uint32_t row, int vf) {
        for (int k = 0; k < 6; ++k)
            ctx->vu0_vf[vf + k] = quad(row + 0x10 * k);
    };
    for (uint32_t i = 0; i != 2; ++i)
    {
        const uint32_t idx = g.ld32(g.ld32(at(0x50)) + slot * 8 + i * 4);
        if (idx == 0xFFFFFFFFu)
            continue;
        const uint32_t key = g.ld32(g.ld32(at(0x60)) + slot * 8 + i * 4);
        const uint32_t block = findBlock([&] { return key; });
        const uint32_t row = SCRATCH + (block << 12) + (key - start(block)) * 0x60 + lane * 4;
        static const uint32_t kOut[6] = {0x80, 0x84, 0x88, 0x90, 0x94, 0x98};
        for (int k = 0; k < 6; ++k)
        {
            ctx->f[k & 1 ? 0 : 1] = FPU_MUL_S(g.ldf(row + 0x10 * k), scale); // (denormal products come out 0)
            g.stf(at(kOut[k]), ctx->f[k & 1 ? 0 : 1]);
        }
        const uint32_t keyAt = g.ld32(at(0x10)) + idx * 4;
        const uint32_t block2 = findBlock([&] { return g.ld32(keyAt); });
        const uint32_t row2 = g.ld32(keyAt) - start(block2);
        const uint32_t n = g.ld32(g.ld32(at(0x20)) + idx * 4);
        const uint32_t base = SCRATCH + (block2 << 12);
        g.st32(at(0xA4), n);
        g.st32(at(0xA8), n);
        g.st32(at(0x74), n);
        g.st32(at(0xA0), base + row2 * 4 + 0xF00); // the row words
        g.st32(at(0x70), base + row2 * 0x60);      // the rows
        // (the game copies these again before it uses them)
        g.st64(at(0xB0), g.ld64(at(0x00)));
        g.st32(at(0xB8), g.ld32(at(0x08)));
        for (uint32_t o = 0; o < 0x20; o += 8)
            g.st64(at(0xC0 + o), g.ld64(at(0x80 + o)));
        g.st64(at(0xE0), g.ld64(at(0xA0)));
        g.st32(at(0xE8), g.ld32(at(0xA8)));
        g.st64(at(0x120), g.ld64(at(0x70)));
        uint32_t word = g.ld32(at(0xE0)), rows = g.ld32(at(0x120));
        const uint32_t end = word + n * 4;
        ctx->vu0_vf[2] = quad(at(0xC0));
        ctx->vu0_vf[3] = quad(at(0xD0));
        if constexpr (Nhanh)
        {
            if (duN(n)) { hang(rdram, ctx, runtime, word, rows, n); continue; }
        }
        // one pipeline step: start a program, then load the next row and its word for the one after
        auto step = [&](uint32_t program, int vf, int vi) {
            runVU0(program);
            const uint32_t w = g.ld32(word);
            word += 4;
            loadRow(rows, vf);
            ctx->vi[vi] = static_cast<uint16_t>(w);
            rows += 0x60;
        };
        if (word != end)
        {
            ctx->vi[1] = static_cast<uint16_t>(g.ld32(word));
            word += 4;
            if (word != end)
            {
                step(0x0, 4, 2);
                if (word != end)
                    step(0x10, 11, 3);
            }
        }
        static const struct { uint32_t program; int vf, vi; } kCycle[4] = {{0x48, 18, 4}, {0x80, 25, 1}, {0xB8, 4, 2}, {0xF0, 11, 3}};
        for (int c = 0; word != end; c = (c + 1) & 3)
            step(kCycle[c].program, kCycle[c].vf, kCycle[c].vi);
        // the tail: the last row and the programs still to run
        auto tail = [&](uint32_t first, int vf, std::initializer_list<uint32_t> then) {
            runVU0(first);
            loadRow(rows, vf);
            for (const uint32_t p : then)
                runVU0(p);
        };
        const int32_t count = static_cast<int32_t>(n);
        if (count == 1)
            tail(0x128, 4, {0x138});
        else if (count == 2)
            tail(0x198, 11, {0x1D0});
        else if (count >= 3)
            switch (count & 3)
            {
            case 0: tail(0x80, 25, {0xB8, 0xF0}); break;
            case 1: tail(0xB8, 4, {0xF0, 0x48}); break;
            case 2: tail(0xF0, 11, {0x48, 0x80}); break;
            default: tail(0x48, 18, {0x80, 0xB8}); break;
            }
    }
    retVoid(ctx);
}

template <bool Nhanh> void timChon(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
{
    using namespace ps2x_decomp;
    const Guest g{rdram, ctx, runtime};
    const uint32_t outIndex = arg(ctx, 0), outLane = arg(ctx, 1);
    const uint32_t a = arg(ctx, 2), b = arg(ctx, 3), c = arg(ctx, 4);
    const Frame frame(ctx, 0x90);
    auto at = [&](uint32_t o) { return frame.at(o); };
    g.stf(at(0x70), ctx->f[12]);
    g.st64(at(0x00), g.ldu64(a));
    g.st32(at(0x08), g.ld32(a + 8));
    g.st64(at(0x10), g.ldu64(b));
    g.st32(at(0x18), g.ld32(b + 8));
    g.st64(at(0x20), g.ldu64(c));
    g.st32(at(0x28), g.ld32(c + 8));
    auto runVU0 = [&](uint32_t program) {
        ctx->vu0_tpc = program;
        runtime->executeVU0Microprogram(rdram, ctx, program);
    };
    ctx->vi[2] = 0;
    ctx->vi[3] = 0x55;
    ctx->vi[4] = 0xAA;
    if constexpr (!Nhanh) runVU0(0x520);

    const uint32_t count = g.ld32(at(0x24));
    const uint32_t floorBits = g.ld32(at(0x70));
    // best[set][lane] (the score as a word) and first[set][lane] (the candidate number + 1, 0 for none)
    int32_t best[2][4], first[2][4];
    for (int set = 0; set < 2; ++set)
        for (int lane = 0; lane < 4; ++lane)
        {
            best[set][lane] = static_cast<int32_t>(floorBits);
            first[set][lane] = 0;
        }
    auto score = [&](int set, int vf, int32_t number) {
        int32_t w[4];
        std::memcpy(w, &ctx->vu0_vf[vf], 16);
        for (int lane = 0; lane < 4; ++lane)
            if (w[lane] > best[set][lane])
            {
                best[set][lane] = w[lane];
                first[set][lane] = number;
            }
    };
    // the candidates go in pairs: (count - 1) rounded down to even of them in the loop, then the last one or two
    // (an odd count uses what vf3 / vf4 already hold); a count of 0 would run for ever, as in the game
    int32_t number = 1;
    if constexpr (Nhanh) { chon(ctx, runtime, count, best, first); goto xong; }
    uint32_t paired; paired = (count - 1) & ~1u;
    for (uint32_t done = 0; done != paired; done += 2)
    {
        runVU0(0x4E8);
        score(0, 3, number);
        score(1, 4, number);
        ++number;
        runVU0(0x4B0);
        score(0, 6, number);
        score(1, 7, number);
        ++number;
    }
    // (the game reads the cop0 Count before and after the loop, into registers it doesn't use)
    if ((count & 1) == 0)
    {
        runVU0(0x4E8);
        score(0, 3, number);
        score(1, 4, number);
        ++number;
        score(0, 6, number);
        score(1, 7, number);
        ++number;
    }
    else
    {
        score(0, 3, number);
        score(1, 4, number);
        ++number;
    }

xong:;
    // f0 = vf9.x times the sum of vf8's lanes, with the VU0 multiply-adds (into ACC.x and vf8.x)
    const __m128 vf9 = ctx->vu0_vf[9], vf8 = ctx->vu0_vf[8];
    auto lane = [](__m128 v, int i) {
        float x[4];
        std::memcpy(x, &v, 16);
        return _mm_set1_ps(x[i]);
    };
    __m128 acc = PS2_VMUL(vf9, lane(vf8, 0));
    acc = PS2_VADD(acc, PS2_VMUL(vf9, lane(vf8, 1)));
    acc = PS2_VADD(acc, PS2_VMUL(vf9, lane(vf8, 2)));
    ctx->vu0_acc = _mm_move_ss(ctx->vu0_acc, acc);
    const __m128 sum = PS2_VADD(acc, PS2_VMUL(vf9, lane(vf8, 3)));
    ctx->vu0_vf[8] = _mm_move_ss(vf8, sum);
    ctx->f[0] = _mm_cvtss_f32(sum);

    // the stack: scores of set 0 at +0x30, set 1 at +0x40, candidate numbers (from 0, -1 none) at +0x50 / +0x60
    for (int set = 0; set < 2; ++set)
        for (int i = 0; i < 4; ++i)
        {
            g.st32(at(0x30 + 0x10 * set + 4 * i), static_cast<uint32_t>(best[set][i]));
            g.st32(at(0x50 + 0x10 * set + 4 * i), static_cast<uint32_t>(first[set][i] - 1));
        }
    auto numberAt = [&](uint32_t numbers, int32_t i) {
        return static_cast<int32_t>(g.ld32(numbers + static_cast<uint32_t>(i * 4)));
    };
    // the best lane of a set: the highest score above the floor; a tie goes to the lower candidate number (with no
    // lane picked yet, the game compares with the word just before the numbers)
    auto bestLane = [&](uint32_t scores, uint32_t numbers, int32_t &top) {
        int32_t pick = -1;
        top = static_cast<int32_t>(g.ld32(at(0x70)));
        for (int32_t i = 0; i < 4; ++i)
        {
            const int32_t v = static_cast<int32_t>(g.ld32(scores + 4 * i));
            if (v > top || (v == top && numberAt(numbers, i) < numberAt(numbers, pick)))
            {
                top = v;
                pick = i;
            }
        }
        return pick;
    };
    int32_t top0, top1;
    const int32_t lane0 = bestLane(at(0x30), at(0x50), top0);
    const int32_t lane1 = bestLane(at(0x40), at(0x60), top1);
    if (top0 < top1)
    {
        g.st32(outIndex, static_cast<uint32_t>(numberAt(at(0x60), lane1)));
        g.st32(outLane, static_cast<uint32_t>(lane1));
    }
    else if (top1 < top0)
    {
        g.st32(outIndex, static_cast<uint32_t>(numberAt(at(0x50), lane0)));
        g.st32(outLane, static_cast<uint32_t>(lane0));
    }
    else
    {
        // a tie: the lower number * 4 + lane
        const int32_t n0 = numberAt(at(0x50), lane0), n1 = numberAt(at(0x60), lane1);
        const bool second = static_cast<int32_t>(static_cast<uint32_t>(n1) * 4 + static_cast<uint32_t>(lane1)) <
                            static_cast<int32_t>(static_cast<uint32_t>(n0) * 4 + static_cast<uint32_t>(lane0));
        g.st32(outIndex, static_cast<uint32_t>(second ? n1 : n0));
        g.st32(outLane, static_cast<uint32_t>(second ? lane1 : lane0));
    }
    retVoid(ctx);
}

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
