#!/usr/bin/env python3
"""va_them3012_zvu.py : SHO, vat ly nga/xo day (RunRowPrograms 0x2A4DB8, VU0) an ~40 ms/luot khi danh nhau. Chay SAU va_them3012_ld.py va _doc.py.
1) lenh VU0 da dich san nhung moi lenh van GIAI MA luc chay: chen thang execUpper/execLower + ham con voi so lenh la hang -> trinh dich tu gap het nhanh giai ma.
2) do dac 'port 7635' (chi de ghi log): moi lan doc thanh ghi goi dong ho -> tat tren Switch."""
import os, re
D = os.path.expanduser('~/hoc/sho-native/runtime/core/src/lib/')
p = D + 'vu0native/vu0_native_core.h'; s = goc = open(p, encoding='utf-8').read()
if 'NX_CHEN' not in s:
    n = 0
    for ten in ('normalizeFmacResult', 'calculateFmacExactResult', 'normalizeFmacExactResult', 'calculateFmacProductSticky', 'applyFmacDest', 'applyFmacDestAcc',
                'applyDest', 'applyDestAcc', 'updateFmacFlags', 'normalizeOperand', 'normalizeResult', 'execUpper'):
        m = re.findall(r'(?m)^    ((?:static |inline |constexpr )*(?:void|bool|float|u?int\d+_t)[ *&]+%s\()' % ten, s)
        if not m: print('khong thay', ten); continue
        s, k = re.subn(r'(?m)^    ((?:static |inline |constexpr )*(?:void|bool|float|u?int\d+_t)[ *&]+%s\()' % ten, r'    NX_CHEN \1', s); n += k
    i = s.index('namespace vu0native'); s = s[:i] + '#define NX_CHEN __attribute__((always_inline)) inline // 30/12: va_them3012_zvu.py\n' + s[i:]
    s = s.replace('NX_CHEN static inline', 'NX_CHEN static').replace('NX_CHEN inline', 'NX_CHEN')
    # moi lenh (hang so) mot ham rieng, dung chung giua cac cho goi: chen het vao ham chuong trinh thi trinh dich het RAM
    a = '    NX_CHEN void execUpper('; assert s.count(a) == 1
    s = s.replace(a, '    template <uint32_t I> __attribute__((noinline)) void execUpperK() { execUpper(I); }\n' + a)
    open(p, 'w', encoding='utf-8', newline='').write(s); print('va vu0', n)
    q = D + 'vu0native/vu0_native_prog.h'; r = open(q, encoding='utf-8').read()
    if 'execUpperK' not in r:
        a = '#ifndef VU0N_COV'; assert r.count(a) == 1
        r = r.replace(a, '#define execUpper(I) execUpperK<(I)>() // 30/12: va_them3012_zvu.py\n' + a); open(q, 'w', encoding='utf-8', newline='').write(r)
p = D + 'ps2_runtime.cpp'; s = open(p, encoding='utf-8').read(); a = 'bool ps2xIoOn7635()\n{\n'
if '// NX: chi la do dac' not in s:
    assert s.count(a) == 1; s = s.replace(a, a + '#if defined(PS2X_NX)\n    return false; // NX: chi la do dac\n#endif\n'); open(p, 'w', encoding='utf-8', newline='').write(s)
print('va 7635')
# 3) goi mot chuong trinh VU0: bo chep qua lai 4 lan + 4 KB sao luu + 2 bang bam (~3.300 lan goi moi luot luc danh nhau). Chi cho cac doan thang (AR, <= 0x1D0) da khop 200 lan.
s = open(p, encoding='utf-8').read(); a = '            const vu0native::RunFn fn = vu0native::find(s_n.image, startPC);\n'
if 'nxVuNhanh' not in s:
    assert s.count(a) == 1; s = s.replace(a, r"""#if defined(PS2X_NX)
            static vu0native::RunFn nxVuNhanh[64] = {};
            if (s_n.image == 1 && startPC <= 0x1D0u) // image AR: cac chuong trinh hang, khong vong lap
            {
                vu0native::RunFn &nf = nxVuNhanh[startPC >> 3];
                if (!nf)
                {
                    const uint32_t k = (1u << 16) | startPC;
                    auto it = s_n.checked.find(k);
                    if (it != s_n.checked.end() && it->second >= s_n.checkRuns && !s_n.failed[k])
                        nf = vu0native::find(1, startPC);
                }
                if (nf)
                {
                    static vu0native::Core c;
                    vu0native::State &S = c.m_state;
                    std::memcpy(S.vf, ctx->vu0_vf, sizeof(S.vf));
                    S.vf[0][0] = S.vf[0][1] = S.vf[0][2] = 0.0f;
                    S.vf[0][3] = 1.0f;
                    for (uint32_t k = 0; k < 16u; ++k)
                        S.vi[k] = static_cast<int16_t>(ctx->vi[k]);
                    S.vi[0] = 0;
                    std::memcpy(S.acc, &ctx->vu0_acc, sizeof(S.acc));
                    S.q = ctx->vu0_q;
                    S.p = ctx->vu0_p;
                    S.i = ctx->vu0_i;
                    uint32_t r0;
                    std::memcpy(&r0, &ctx->vu0_r, 4);
                    S.r = 0x3F800000u | (r0 & 0x007FFFFFu);
                    S.pc = startPC;
                    S.mac = ctx->vu0_mac_flags;
                    S.clip = ctx->vu0_clip_flags;
                    S.status = ctx->vu0_status;
                    S.top = 0u;
                    S.itop = ctx->vu0_itop;
                    S.branchPending = false;
                    S.branchTarget = S.branchDelay = 0u;
                    c.m_workingClip = S.clip;
                    c.m_viBranchBackupValid = false;
                    c.m_mem = vu0Data;
                    uint64_t fpcr;
                    __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
                    if ((fpcr & (3ull << 22)) != (3ull << 22))
                        __asm__ volatile("msr fpcr, %0\n isb" : : "r"(fpcr | (3ull << 22)) : "memory");
                    (void)nf(c, s_n.hwVf0);
                    if ((fpcr & (3ull << 22)) != (3ull << 22))
                        __asm__ volatile("msr fpcr, %0\n isb" : : "r"(fpcr) : "memory");
                    std::memcpy(ctx->vu0_vf, S.vf, sizeof(S.vf));
                    ctx->vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    for (uint32_t k = 1; k < 16u; ++k)
                        ctx->vi[k] = static_cast<uint16_t>(S.vi[k]);
                    ctx->vi[0] = 0;
                    std::memcpy(&ctx->vu0_acc, S.acc, sizeof(S.acc));
                    ctx->vu0_q = S.q;
                    ctx->vu0_p = S.p;
                    ctx->vu0_i = S.i;
                    ctx->vu0_r = _mm_castsi128_ps(_mm_set1_epi32(static_cast<int32_t>(S.r)));
                    ctx->vu0_mac_flags = S.mac;
                    ctx->vu0_clip_flags = S.clip;
                    ctx->vu0_clip_flags2 = S.clip;
                    ctx->vu0_status = static_cast<uint16_t>(S.status);
                    ctx->vu0_pc = S.pc;
                    ctx->vu0_tpc = S.pc;
                    ctx->vu0_vpu_stat = ctx->vu0_vpu_stat & 0xFF00u;
                    ctx->vu0_vpu_stat2 = 0;
                    ++s_n.nativeRuns;
                    return;
                }
            }
#endif
""" + a); open(p, 'w', encoding='utf-8', newline='').write(s)
print('va goi VU0 nhanh')
