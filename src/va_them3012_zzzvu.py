#!/usr/bin/env python3
"""va_them3012_zzzvu.py : lenh so hoc VU0 (cong/tru/nhan/nhan-cong 4 lan mot luc) bang NEON.
Ban cu tinh tung lan mot, moi lan lai tinh lai bang double de biet co (flag): ~300 lenh may cho moi lenh VU0. Bo giai vat ly goi hang chuc nghin lenh moi luot.
Loi di nhanh chi nhan khi moi lan nam trong khoang chac chan cho ket qua + co y het; con lai (tran, so cuc nho, inf/nan) quay ve cach cu.
Thu: co file C:/port/work_x360/thu_vu.flag luc build -> sinh nx_thu_vu.h, NRO tu so hai cach voi so ngau nhien luc mo, ghi log [nx thuvu]."""
import os, re
H = os.path.expanduser('~/hoc/sho-native/'); V = H + 'runtime/core/src/lib/vu0native/'
p = V + 'vu0_native_core.h'; s = open(p, encoding='utf-8').read()
if 'nxNhanh' not in s:
    a = '    template <uint32_t I> __attribute__((noinline)) void execUpperK() { execUpper(I); }\n'; assert s.count(a) == 1
    s = s.replace('#include <cmath>\n', '#include <cmath>\n#if defined(__ARM_NEON)\n#include <arm_neon.h>\n#endif\n', 1)
    s = s.replace(a, r'''#if defined(__ARM_NEON) // 30/12: va_them3012_zzzvu.py
    struct NxMa { int loai; int toan; bool acc; }; // loai: 0 khong, 1 cong, 2 tru, 3 nhan, 4 acc+nhan, 5 acc-nhan, 6 max, 7 min; toan: 0-3 bc, 4 vec, 5 q, 6 i
    static constexpr NxMa nxGiaiMa(uint32_t I)
    {
        const uint32_t op = I & 0x3Fu; const bool sp = op >= 0x3Cu; const uint32_t m = sp ? ((I & 3u) | ((I >> 4) & 0x7Cu)) : op;
        if (m <= 0x0Fu) { const int l[4] = {1, 2, 4, 5}; return {l[m >> 2], int(m & 3u), sp}; }
        if (m >= 0x18u && m <= 0x1Bu) return {3, int(m & 3u), sp};
        switch (m)
        {
        case 0x1Cu: return {3, 5, sp}; case 0x1Eu: return {3, 6, sp};
        case 0x20u: return {1, 5, sp}; case 0x21u: return {4, 5, sp}; case 0x22u: return {1, 6, sp}; case 0x23u: return {4, 6, sp};
        case 0x24u: return {2, 5, sp}; case 0x25u: return {5, 5, sp}; case 0x26u: return {2, 6, sp}; case 0x27u: return {5, 6, sp};
        case 0x28u: return {1, 4, sp}; case 0x29u: return {4, 4, sp}; case 0x2Au: return {3, 4, sp}; case 0x2Cu: return {2, 4, sp}; case 0x2Du: return {5, 4, sp};
        default: break;
        }
        if (!sp)
        {
            if (m >= 0x10u && m <= 0x13u) return {6, int(m & 3u), false};
            if (m >= 0x14u && m <= 0x17u) return {7, int(m & 3u), false};
            if (m == 0x1Du) return {6, 6, false}; if (m == 0x1Fu) return {7, 6, false};
            if (m == 0x2Bu) return {6, 4, false}; if (m == 0x2Fu) return {7, 4, false};
        }
        return {0, 0, false};
    }
    static NX_CHEN float32x4_t nxChuan(float32x4_t v) // so cuc nho -> 0 co dau
    {
        const uint32x4_t b = vreinterpretq_u32_f32(v), z = vceqzq_u32(vandq_u32(b, vdupq_n_u32(0x7F800000u)));
        return vreinterpretq_f32_u32(vbicq_u32(b, vandq_u32(z, vdupq_n_u32(0x7FFFFFFFu))));
    }
    template <uint32_t I> NX_CHEN bool nxNhanh()
    {
        constexpr NxMa M = nxGiaiMa(I); constexpr uint32_t d = DEST(I), fd = FD(I);
        if constexpr (M.loai == 0 || d == 0u) return false;
        else
        {
            m_currentUpperInstruction = I;
            const uint32x4_t md = {d & 8u ? ~0u : 0u, d & 4u ? ~0u : 0u, d & 2u ? ~0u : 0u, d & 1u ? ~0u : 0u};
            const float32x4_t a = nxChuan(vld1q_f32(m_state.vf[FS(I)]));
            float32x4_t b;
            if constexpr (M.toan < 4) b = nxChuan(vld1q_dup_f32(&m_state.vf[FT(I)][M.toan]));
            else if constexpr (M.toan == 4) b = nxChuan(vld1q_f32(m_state.vf[FT(I)]));
            else if constexpr (M.toan == 5) b = nxChuan(vld1q_dup_f32(&m_state.q));
            else b = nxChuan(vld1q_dup_f32(&m_state.i));
            float *dst = M.acc ? m_state.acc : m_state.vf[fd];
            const auto ghi = [&](float32x4_t r) {
                if (!M.acc && fd == 0u && !ps2xVuVf0Writable()) return;
                if constexpr (d == 15u) vst1q_f32(dst, r); else vst1q_f32(dst, vbslq_f32(md, r, vld1q_f32(dst)));
            };
            const uint32x4_t tuyet = vdupq_n_u32(0x7FFFFFFFu);
            if constexpr (M.loai >= 6)
            {
                const uint32x4_t lon = vmaxq_u32(vandq_u32(vreinterpretq_u32_f32(a), tuyet), vandq_u32(vreinterpretq_u32_f32(b), tuyet));
                if (vmaxvq_u32(lon) >= 0x7F800000u) return false;
                ghi(M.loai == 6 ? vbslq_f32(vcgtq_f32(a, b), a, b) : vbslq_f32(vcltq_f32(a, b), a, b));
                return true;
            }
            else
            {
                float32x4_t r; uint32x4_t khong, tot; uint32_t them = 0u;
                const uint32x4_t kp = vorrq_u32(vceqzq_f32(a), vceqzq_f32(b));
                if constexpr (M.loai == 1) { r = a + b; khong = vceqq_f32(a, vnegq_f32(b)); }
                else if constexpr (M.loai == 2) { r = a - b; khong = vceqq_f32(a, b); }
                else if constexpr (M.loai == 3) { r = a * b; khong = kp; }
                else
                {
                    const float32x4_t c = nxChuan(vld1q_f32(m_state.acc));
                    if constexpr (M.loai == 4) r = c + a * b; else r = c - a * b;
                    khong = vandq_u32(vceqzq_f32(c), kp);
                }
                const uint32x4_t rb = vreinterpretq_u32_f32(r), rm = vandq_u32(rb, tuyet);
                khong = vandq_u32(khong, vceqzq_u32(rm));
                tot = vorrq_u32(khong, vcltq_u32(vsubq_u32(rm, vdupq_n_u32(0x21800000u)), vdupq_n_u32(0x7E800000u - 0x21800000u)));
                if constexpr (M.loai >= 4)
                {
                    const float32x4_t t = vmulq_f32(a, b); const uint32x4_t tb = vreinterpretq_u32_f32(t), tm = vandq_u32(tb, tuyet);
                    tot = vandq_u32(tot, vorrq_u32(kp, vcltq_u32(vsubq_u32(tm, vdupq_n_u32(0x03800000u)), vdupq_n_u32(0x7E800000u - 0x03800000u))));
                    const uint64x2_t g = vreinterpretq_u64_u32(vandq_u32(md, vorrq_u32(vandq_u32(kp, vdupq_n_u32(1u)), vandq_u32(vshrq_n_u32(tb, 30), vdupq_n_u32(2u)))));
                    const uint64_t h = vgetq_lane_u64(g, 0) | vgetq_lane_u64(g, 1); them = static_cast<uint32_t>(h | (h >> 32));
                }
                if constexpr (d != 15u) tot = vornq_u32(tot, md);
                if (vminvq_u32(tot) == 0u) return false;
                const uint32x4_t w = {d & 8u, d & 4u, d & 2u, d & 1u};
                const uint32x4_t am = vreinterpretq_u32_s32(vshrq_n_s32(vreinterpretq_s32_u32(rb), 31));
                const uint32_t mac = vaddvq_u32(vaddq_u32(vandq_u32(w, khong), vshlq_n_u32(vandq_u32(w, am), 4)));
                m_out->fmac = true; m_out->mac = mac; m_out->status = (mac & 0x0Fu ? 1u : 0u) | (mac & 0xF0u ? 2u : 0u); m_out->extraSticky = them;
                ghi(r);
                return true;
            }
        }
    }
    template <uint32_t I> __attribute__((noinline)) void execUpperCham() { execUpper(I); }
    template <uint32_t I> __attribute__((noinline)) void execUpperK() { if (!nxNhanh<I>()) execUpperCham<I>(); }
#else
    template <uint32_t I> __attribute__((noinline)) void execUpperK() { execUpper(I); }
#endif
''')
    open(p, 'w', encoding='utf-8', newline='').write(s); print('va vu0 neon')
else: print('da co vu0 neon')
t = H + 'decomp/runtime/nx_thu_vu.h'; g = H + 'decomp/runtime/nx_giai.cpp'
if os.path.exists('/mnt/c/port/work_x360/thu_vu.flag'):
    L = sorted({x for f in ('A', 'AR', 'B') for x in re.findall(r'execUpper\((0x[0-9A-Fa-f]+u?)\)', open(V + 'vu0_program_%s.inc' % f).read())}); print('thu', len(L), 'lenh')
    open(t, 'w').write(r'''// sinh ra boi va_them3012_zzzvu.py : so cach NEON voi cach cu
static uint32_t nxNg() { static uint64_t x = 88172645463325252ull; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return uint32_t(x >> 16); }
static float nxSo()
{
    const uint32_t k = nxNg() % 32u; uint32_t b;
    static const uint32_t dac[8] = {0u, 0x80000000u, 0x3F800000u, 0xBF800000u, 0x7F800000u, 0x7FC00000u, 0x00012345u, 0x7F7FFFFFu};
    if (k < 8u) b = dac[k < 4u ? k : (nxNg() % 8u)]; else if (k < 10u) b = nxNg(); else b = (nxNg() & 0x807FFFFFu) | ((127u - 12u + nxNg() % 24u) << 23);
    float f; std::memcpy(&f, &b, 4); return f;
}
template <uint32_t I> static void nxThuMot(uint32_t &sai, uint32_t &nhanh, uint32_t &tong)
{
    for (int l = 0; l < 300; ++l)
    {
        static Core a, b; vu0native::Out oa{}, ob{};
        for (auto &v : a.m_state.vf) for (float &x : v) x = nxSo();
        a.m_state.vf[0][0] = a.m_state.vf[0][1] = a.m_state.vf[0][2] = 0.0f; a.m_state.vf[0][3] = 1.0f;
        for (float &x : a.m_state.acc) x = nxSo(); a.m_state.q = nxSo(); a.m_state.i = nxSo();
        if (l & 1) for (int c = 0; c < 4; ++c) a.m_state.acc[c] = -(a.m_state.vf[Core::nxFs(I)][c] * a.m_state.vf[Core::nxFt(I)][c]); // triet tieu
        std::memcpy(static_cast<void *>(&b), static_cast<const void *>(&a), sizeof a); a.m_out = &oa; b.m_out = &ob;
        a.template execUpperCham<I>(); ++tong;
        if (!b.template nxNhanh<I>()) continue;
        ++nhanh;
        if (std::memcmp(a.m_state.vf, b.m_state.vf, sizeof a.m_state.vf) || std::memcmp(a.m_state.acc, b.m_state.acc, 16) || oa.fmac != ob.fmac || oa.mac != ob.mac || oa.status != ob.status || oa.extraSticky != ob.extraSticky)
        {
            if (sai++ < 12u) std::fprintf(stderr, "[nx thuvu] SAI %08x mac %x/%x st %x/%x them %x/%x\n", I, oa.mac, ob.mac, oa.status, ob.status, oa.extraSticky, ob.extraSticky);
        }
    }
}
template <uint32_t... I> static void nxThuHet()
{
    uint64_t f; __asm__ volatile("mrs %0, fpcr" : "=r"(f)); __asm__ volatile("msr fpcr, %0\n isb" : : "r"(f | (3ull << 22)) : "memory");
    uint32_t sai = 0, nhanh = 0, tong = 0; (nxThuMot<I>(sai, nhanh, tong), ...);
    __asm__ volatile("msr fpcr, %0\n isb" : : "r"(f) : "memory");
    std::fprintf(stderr, "[nx thuvu] XONG: %u lan, di nhanh %u, SAI %u\n", tong, nhanh, sai);
}
static void nxThuVu() { nxThuHet<''' + ', '.join(L) + '''>(); }
''')
    s = open(p, encoding='utf-8').read()
    if 'nxFs(' not in s:
        s = s.replace('    struct NxMa {', '    static constexpr uint32_t nxFs(uint32_t i) { return FS(i); }\n    static constexpr uint32_t nxFt(uint32_t i) { return FT(i); }\n    struct NxMa {', 1); open(p, 'w', encoding='utf-8', newline='').write(s)
    s = open(g, encoding='utf-8').read()
    if 'nx_thu_vu.h' not in s:
        s = s.replace('void nxGiaiCai(PS2Runtime &runtime)\n{\n', '#include "nx_thu_vu.h"\nvoid nxGiaiCai(PS2Runtime &runtime)\n{\n    nxThuVu();\n', 1); assert 'nxThuVu();' in s; open(g, 'w', encoding='utf-8', newline='').write(s)
    print('ban THU')
