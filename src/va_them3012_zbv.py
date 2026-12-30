#!/usr/bin/env python3
"""va_them3012_zbv.py : SHO, bo phan dung lenh ve PS2 ma khong ai dung. Chay SAU va_them3012_doc.py (cung file ps2_runtime.cpp, file do khoi phuc tu bak).
O che do LIBRW ALONE, VU1 khong chay (port 5502) nen goi lenh VIF/VU1 do RxPipelineExecute dung cho mo hinh va phong bi vut di;
librw ve tu du lieu goc, da ghi lai TRUOC khi vao ham. Bo:
 0x2544B8 AtomicDefaultRenderCallBack : tra atomic (nhu cong tac 0145 cua tac gia), xoa co lockedSinceLastInst nhu pipeline van lam
 0x25C078 ve sector cua phong           : tra sector (buoc gom vat nhin thay 0x25E908 van chay)
 0x144CC0 BuildViewVolume               : khoi non den pin, chi de danh dau alpha cua GS (sho patch 0220: librw bo) -> 1 tam giac rong
Tat: NX_BOVE=0 (1 = chi mo hinh, 2 = + phong, 3 = + khoi non, mac dinh 3)."""
import os
p = os.path.expanduser('~/hoc/sho-native/runtime/core/src/lib/ps2_runtime.cpp')
s = goc = open(p, encoding='utf-8').read()
def d(a, b):
    global s; assert s.count(a) == 1, (s.count(a), a[:80]); s = s.replace(a, b)
if 'NX_BOVE' not in s:
    d('0x327C60u, 0x33E740u, 0x33E744u, 0x33E850u,\n};', '0x327C60u, 0x33E740u, 0x33E744u, 0x33E850u,\n    0x25C078u, 0x144CC0u, // 30/12: va_them3012_zbv.py\n};')
    d('''        ps2xUi2DNoteModel4866();
    // port 5526:''', '''        ps2xUi2DNoteModel4866();
#if defined(PS2X_NX)
    if (isCall && (targetPc == 0x2544B8u || targetPc == 0x25C078u || targetPc == 0x144CC0u)) // va_them3012_zbv.py
    {
        static const int nxBoVe = [] { const char *e = std::getenv("NX_BOVE"); const int v = e && *e ? std::atoi(e) : 3; std::fprintf(stderr, "[nx bo ve] muc %d\\n", v); return v; }();
        const uint32_t a0 = getRegU32(ctx, 4), o = a0 & 0x1FFFFFFu;
        auto w32 = [&](uint32_t a, uint32_t v) { std::memcpy(rdram + (a & 0x1FFFFFFu), &v, 4); };
        auto r32 = [&](uint32_t a) { uint32_t v; std::memcpy(&v, rdram + (a & 0x1FFFFFFu), 4); return v; };
        const int can = targetPc == 0x2544B8u ? 1 : targetPc == 0x25C078u ? 2 : 3;
        if (nxBoVe >= can && o >= 0x1000u && o < 0x1FFF000u && noVu14889())
        {
            if (can == 1)
            {
                const uint32_t geo = r32(o + 0x18u) & 0x1FFFFFFu;
                if (geo >= 0x1000u && geo < 0x1FFF000u)
                    rdram[geo + 0xCu] = 0u, rdram[geo + 0xDu] = 0u;
            }
            else if (can == 3)
            {
                w32(0x3384C0u, 3u);
                w32(0x3384C4u, 3u);
                std::memset(rdram + 0x6B55C8u, 0, 3u * 0x24u);
                const uint16_t tam[3] = {0u, 1u, 2u};
                std::memcpy(rdram + 0x6BE268u, tam, sizeof tam);
                w32(r32(o + 0x1D0u) != 0u ? o + 0x1C4u : o + 0x1A8u, 0u);
            }
            if (can != 3)
                setReturnU32(ctx, a0);
            ctx->pc = fallthroughPc;
            return true;
        }
    }
#endif
    // port 5526:''')
if s != goc: open(p, 'w', encoding='utf-8', newline='').write(s)
print('va bo ve')
