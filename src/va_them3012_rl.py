#!/usr/bin/env python3
"""va_them3012_rl.py [--tra] : SHO, ps2x_ui2d.cpp rasterList (ve lai 2D bang CPU cho moi lenh chep GS->GS, luong GS ton ~15 ms/khung o benh vien).
Nho ket qua: cung noi dung nen + cung danh sach ve + cung texture -> dung lai, khong ve lai. Tat: NX_RL=0. Log '[nx rl]' moi 10 s."""
import os, shutil, sys
p = os.path.expanduser('~/hoc/sho-native/runtime/core/src/lib/ps2x_ui2d.cpp'); B = '.bak-20261230rl'
if '--tra' in sys.argv: shutil.copy(p + B, p); os.utime(p); print('tra'); sys.exit()
if not os.path.exists(p + B): shutil.copy(p, p + B)
s = open(p + B, encoding='utf-8').read()
def d(a, b, n=1):
    global s; assert s.count(a) == n, (s.count(a), a); s = s.replace(a, b)
d('    void rasterList(const Stream &b, uint32_t fbp,', '''    // NX 30/12: xem va_them3012_rl.py
    struct NxRl
    {
        uint64_t k1 = 0u, k2 = 0u, dung = 0u;
        std::vector<uint32_t> px;
        std::vector<std::shared_ptr<const Ps2xUi2DTexture>> giu; // giu texture song de dia chi khong bi dung lai
    };
    struct NxBam
    {
        uint64_t a = 0x9E3779B97F4A7C15ull, b = 0xC2B2AE3D27D4EB4Full;
        void so(uint64_t v)
        {
            a = (a ^ v) * 0xFF51AFD7ED558CCDull;
            a ^= a >> 32;
            b = (b + v) * 0xC4CEB9FE1A85EC53ull;
            b ^= b >> 29;
        }
        void khoi(const void *p, size_t n)
        {
            const uint8_t *q = static_cast<const uint8_t *>(p);
            for (; n >= 8u; n -= 8u, q += 8)
            {
                uint64_t v;
                std::memcpy(&v, q, 8u);
                so(v);
            }
            if (n)
            {
                uint64_t v = 0u;
                std::memcpy(&v, q, n);
                so(v);
            }
        }
    };
    void rasterList(const Stream &b, uint32_t fbp,''')
d('''        const Ps2xUi2DFrame &f = *b.f;
        for (const Ps2xUi2DDraw &d : f.draws)
        {
            if (d.pictureOf) // (sho patch 0277: librw's own picture: not in the CPU copy)
                continue;
            const Ps2xUi2DTexture *tex = nullptr;
''', '''        const Ps2xUi2DFrame &f = *b.f;
        static const bool nxOn = [] { const char *e = std::getenv("NX_RL"); return !(e && *e == '0'); }();
        static NxRl nxO[8];
        static uint64_t nxLuot = 0u, nxGoi = 0u, nxTrung = 0u, nxDiem = 0u;
        static double nxMs = 0.0;
        static auto nxT0 = std::chrono::steady_clock::now();
        const auto nxT = std::chrono::steady_clock::now();
        NxBam nxB;
        std::vector<std::shared_ptr<const Ps2xUi2DTexture>> nxGiu;
        if (nxOn)
        {
            nxB.so((static_cast<uint64_t>(rx0) << 48) | (static_cast<uint64_t>(ry0) << 32) | (static_cast<uint64_t>(rw) << 16) | rh);
            nxB.khoi(px.data(), px.size() * 4u);
            for (const Ps2xUi2DDraw &d : f.draws)
            {
                if (d.pictureOf)
                    continue;
                std::shared_ptr<const Ps2xUi2DTexture> t;
                if (d.texKey)
                {
                    auto it = b.tex.find(d.texKey);
                    if (it != b.tex.end())
                        t = it->second;
                    else
                        for (const auto &x : f.textures)
                            if (x->key == d.texKey)
                                t = x;
                    if (t && (nxGiu.empty() || nxGiu.back() != t))
                        nxGiu.push_back(t);
                }
                nxB.so(reinterpret_cast<uintptr_t>(t.get()) ^ (d.texKey ? 1u : 0u));
                nxB.so((static_cast<uint64_t>(d.count) << 32) | (static_cast<uint64_t>(d.wms & 0xFF) << 24) | (static_cast<uint64_t>(d.wmt & 0xFF) << 16) | (static_cast<uint64_t>(d.tfx & 0xFF) << 8) | static_cast<uint64_t>(d.tcc ? 1u : 0u));
                nxB.so((static_cast<uint64_t>(d.alphaKept ? 1u : 0u) << 56) | (static_cast<uint64_t>(d.ate ? 1u : 0u) << 48) | (static_cast<uint64_t>(d.atst & 0xFF) << 40) | (static_cast<uint64_t>(static_cast<uint32_t>(d.afail) & 0xFF) << 32) | (static_cast<uint64_t>(static_cast<uint32_t>(static_cast<int>(d.aref))) & 0xFFFFFFFFull));
                nxB.so((static_cast<uint64_t>(d.abe ? 1u : 0u) << 40) | (static_cast<uint64_t>(d.a & 0xF) << 32) | (static_cast<uint64_t>(d.b & 0xF) << 28) | (static_cast<uint64_t>(d.c & 0xF) << 24) | (static_cast<uint64_t>(d.d & 0xF) << 20) | static_cast<uint64_t>(static_cast<uint32_t>(static_cast<int>(d.fix)) & 0xFFFFu));
                if (d.first < f.verts.size())
                    nxB.khoi(&f.verts[d.first], std::min<size_t>(d.count, f.verts.size() - d.first) * sizeof(f.verts[0]));
            }
            ++nxGoi;
            NxRl *cu = &nxO[0];
            for (NxRl &o : nxO)
            {
                if (o.dung && o.k1 == nxB.a && o.k2 == nxB.b && o.px.size() == px.size())
                {
                    std::memcpy(px.data(), o.px.data(), px.size() * 4u);
                    o.dung = ++nxLuot;
                    ++nxTrung;
                    nxMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - nxT).count();
                    return;
                }
                if (o.dung < cu->dung)
                    cu = &o;
            }
            cu->k1 = nxB.a, cu->k2 = nxB.b, cu->dung = 0u;
        }
        struct NxCuoi
        {
            std::function<void()> f;
            ~NxCuoi() { f(); }
        } nxCuoi{[&]
        {
            if (nxOn)
                for (NxRl &o : nxO)
                    if (o.dung == 0u && o.k1 == nxB.a && o.k2 == nxB.b)
                    {
                        o.px = px;
                        o.giu = std::move(nxGiu);
                        o.dung = ++nxLuot;
                        break;
                    }
            const auto t = std::chrono::steady_clock::now();
            nxMs += std::chrono::duration<double, std::milli>(t - nxT).count();
            nxDiem += px.size();
            if (std::chrono::duration<double>(t - nxT0).count() > 10.0)
            {
                std::fprintf(stderr, "[nx rl] 10 s: %llu lan ve lai 2D bang CPU, %llu dung lai, %.1f ms/giay, %llu diem | lan cuoi: fbp %x %u,%u %ux%u, %zu lenh %zu dinh, bam %016llx\\n",
                             static_cast<unsigned long long>(nxGoi), static_cast<unsigned long long>(nxTrung), nxMs / std::chrono::duration<double>(t - nxT0).count(),
                             static_cast<unsigned long long>(nxDiem), fbp, rx0, ry0, rw, rh, f.draws.size(), f.verts.size(), static_cast<unsigned long long>(nxB.a));
                nxT0 = t;
                nxGoi = nxTrung = nxDiem = 0u;
                nxMs = 0.0;
            }
        }};
        for (const Ps2xUi2DDraw &d : f.draws)
        {
            if (d.pictureOf) // (sho patch 0277: librw's own picture: not in the CPU copy)
                continue;
            const Ps2xUi2DTexture *tex = nullptr;
''')
i = s.index('#include <'); s = s[:i] + '#include <chrono>\n#include <functional>\n' + s[i:]
if s != open(p, encoding='utf-8').read(): open(p, 'w', encoding='utf-8', newline='').write(s)
print('va rasterList')
