#!/usr/bin/env python3
"""va_them3012_doc.py [--tra] : SHO
1) ps2_iso.cpp: doc anh dia khong qua stdio (newlib doc the tung 1 KB, moi lan mot lan goi he thong): lan lon doc thang mot phat,
   lan nho qua bo dem 32 KB x 12. Tat: NX_DOC=0.
2) luong game ngo dong ho EE moi 50 us thay 10 us (NX_CHOT = so tick 19,2 MHz, mac dinh 960; 192 = nhu cu)."""
import os, shutil, sys
D = os.path.expanduser('~/hoc/sho-native/'); B = '.bak-20261230doc'
def va(f, *cap):
    p = D + f
    if '--tra' in sys.argv:
        if os.path.exists(p + B): shutil.copy(p + B, p); os.utime(p); print('tra', f)
        return
    if not os.path.exists(p + B): shutil.copy(p, p + B)
    s = open(p + B, encoding='utf-8').read()
    for a, b, n in cap:
        assert s.count(a) == n, (f, s.count(a), a); s = s.replace(a, b)
    if s != open(p, encoding='utf-8').read(): open(p, 'w', encoding='utf-8', newline='').write(s)
    print('va', f)
va('runtime/core/src/lib/ps2_iso.cpp',
   ('std::fclose(', 'nxDong(', 5),
   ('#include <vector>\n', '''#include <vector>
#if defined(__SWITCH__)
#include <memory>
#include <unistd.h>
namespace // 30/12: xem va_them3012_doc.py
{
    constexpr size_t kNxKhoi = 32768u;
    struct NxO { std::FILE *f = nullptr; uint64_t at = 0u; size_t co = 0u; uint64_t dung = 0u; std::unique_ptr<uint8_t[]> b; } s_nxO[12];
    std::mutex s_nxDocKhoa;
    uint64_t s_nxLuot = 0u;
    bool nxThang(int fd, uint64_t at, uint8_t *d, size_t n, size_t &r)
    {
        r = 0u;
        if (::lseek(fd, static_cast<off_t>(at), SEEK_SET) < 0)
            return false;
        while (r < n)
        {
            const ssize_t k = ::read(fd, d + r, n - r);
            if (k < 0)
                return false;
            if (k == 0)
                break;
            r += static_cast<size_t>(k);
        }
        return true;
    }
    bool nxDoc(std::FILE *f, uint64_t at, uint8_t *d, size_t n, size_t *got)
    {
        std::lock_guard<std::mutex> khoa(s_nxDocKhoa);
        const int fd = ::fileno(f);
        size_t xong = 0u;
        while (xong < n)
        {
            const uint64_t vt = at + xong, goc = vt & ~static_cast<uint64_t>(kNxKhoi - 1u);
            const size_t con = n - xong;
            if (vt == goc && con >= kNxKhoi)
            {
                const size_t k = con & ~(kNxKhoi - 1u);
                size_t r = 0u;
                if (!nxThang(fd, vt, d + xong, k, r))
                    return false;
                xong += r;
                if (r < k)
                    break;
                continue;
            }
            NxO *o = nullptr;
            for (NxO &x : s_nxO)
                if (x.f == f && x.at == goc && x.b)
                    o = &x;
            if (!o)
            {
                o = &s_nxO[0];
                for (NxO &x : s_nxO)
                    if (x.dung < o->dung)
                        o = &x;
                if (!o->b)
                    o->b.reset(new uint8_t[kNxKhoi]);
                o->f = nullptr;
                if (!nxThang(fd, goc, o->b.get(), kNxKhoi, o->co))
                    return false;
                o->f = f;
                o->at = goc;
            }
            o->dung = ++s_nxLuot;
            const size_t le = static_cast<size_t>(vt - goc);
            if (le >= o->co)
                break;
            const size_t k = std::min(con, o->co - le);
            std::memcpy(d + xong, o->b.get() + le, k);
            xong += k;
            if (o->co < kNxKhoi && le + k >= o->co)
                break;
        }
        if (got)
            *got = xong;
        return true;
    }
    int nxDong(std::FILE *f)
    {
        std::lock_guard<std::mutex> khoa(s_nxDocKhoa);
        for (NxO &x : s_nxO)
            if (x.f == f)
                x.f = nullptr, x.dung = 0u;
        return std::fclose(f);
    }
}
#else
static inline int nxDong(std::FILE *f) { return std::fclose(f); }
#endif
''', 1),
   ('''        if (got)
            *got = 0u;
#if defined(_WIN32)
        if (_fseeki64(''', '''        if (got)
            *got = 0u;
#if defined(__SWITCH__)
        static const bool nxOn = [] { const char *e = std::getenv("NX_DOC"); return !(e && *e == '0'); }();
        if (nxOn)
            return nxDoc(file, offset, static_cast<uint8_t *>(dst), n, got);
#endif
#if defined(_WIN32)
        if (_fseeki64(''', 1))
va('runtime/core/src/lib/ps2_runtime.cpp',
   ('uint64_t g_nxChotTick = 0;', 'uint64_t g_nxChotNhip = [] { const char *e = std::getenv("NX_CHOT"); const int v = e ? std::atoi(e) : 0; return static_cast<uint64_t>(v > 0 ? v : 960); }(); // 30/12: 50 us (truoc 192 = 10 us)\nuint64_t g_nxChotTick = 0;', 1),
   ('now - g_nxChotTick >= 192u', 'now - g_nxChotTick >= g_nxChotNhip', 1))
va('decomp/runtime/ps2x_decomp.cpp',
   ('extern uint64_t g_nxChotTick; // ps2_runtime.cpp', 'extern uint64_t g_nxChotTick, g_nxChotNhip; // ps2_runtime.cpp', 1),
   ('return t - g_nxChotTick < 192u;', 'return t - g_nxChotTick < g_nxChotNhip;', 1),
   # loi co tu 26/12: ham da bi thay bang moc (replaceFunction, vd 0x1957F8 ban do) van bi ghi vao bang goi thang -> moc bi bo qua -> ban do trong
   ('        g_gameFunctionTable[slot] = gates()[i];\n', '        g_gameFunctionTable[slot] = gates()[i];\n#if defined(PS2X_NX)\n        nxCongCua()[e.addr] = gates()[i];\n#endif\n', 1),
   ('static NxNhanh s_nxNhanh[4096];\n', 'static NxNhanh s_nxNhanh[4096];\nstatic bool nxConCong(uint32_t pc) // o bang ham con la cong cua minh, chua bi moc nao thay\n{\n    const auto it = nxCongCua().find(pc);\n    uint32_t slot = 0u;\n    return it != nxCongCua().end() && tableSlot(pc, slot) && g_gameFunctionTable[slot] == it->second;\n}\n', 1),
   ('    if (o.key == e.addr || !nxNhanhOn() ||', '    if (o.key == e.addr || !nxNhanhOn() || !nxConCong(e.addr) ||', 1),
   ('    std::vector<ps2x_decomp::Fn> &gates()\n', '    std::unordered_map<uint32_t, ps2x_decomp::Fn> &nxCongCua()\n    {\n        static std::unordered_map<uint32_t, ps2x_decomp::Fn> s;\n        return s;\n    }\n    std::vector<ps2x_decomp::Fn> &gates()\n', 1))
