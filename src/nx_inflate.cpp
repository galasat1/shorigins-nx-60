// Giai nen zlib cua game (0x212848) bang libz may that: ban cu chay tung byte qua bo nho game, ~210 KB/s luc nap man
#include <switch.h>
#include <zlib.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>
namespace {
constexpr uint32_t RAM = 0x2000000u, M = RAM - 1u;
struct May { z_stream z{}; ~May() { inflateEnd(&z); } };
std::unordered_map<uint32_t, std::unique_ptr<May>> g_may;
uint64_t g_ra, g_lan, g_ns, g_luong; u64 g_bao;
uint32_t l32(uint8_t *r, uint32_t a) { uint32_t v; std::memcpy(&v, r + (a & M), 4); return v; }
uint64_t l64(uint8_t *r, uint32_t a) { uint64_t v; std::memcpy(&v, r + (a & M), 8); return v; }
void s32_(uint8_t *r, uint32_t a, uint32_t v) { std::memcpy(r + (a & M), &v, 4); }
void s64_(uint8_t *r, uint32_t a, uint64_t v) { std::memcpy(r + (a & M), &v, 8); }
bool ram(uint32_t a, uint32_t n) { const uint32_t v = a >> 28; return (v == 0 || v == 2 || v == 3 || v == 8 || v == 10) && (a & 0x0FFFFFFFu) < RAM && n <= RAM - (a & M); }
}
// true: da lam, v0 = ma tra ve. false: de ban cu cua game lam
bool nxInflate(uint8_t *r, uint32_t strm, uint32_t flush, uint32_t &v0)
{
    static const bool tat = [] { const char *e = getenv("NX_INFLATE"); return e && *e == '0'; }();
    if (tat || !strm || !ram(strm, 0x48))
        return false;
    const uint32_t st = l32(r, strm + 0x24), out = l32(r, strm + 0x10), in = l32(r, strm);
    uint32_t nin = l32(r, strm + 4), nout = l32(r, strm + 0x14);
    if (!st || !out || (!in && nin) || !ram(st, 0x2540))
        return false;
    const uint32_t mode = l32(r, st);
    if (mode == 0 && l32(r, st + 0x48) == 0) { // HEAD, chua doc bit nao: luong moi
        if (!ram(out, nout) || (nin && !ram(in, nin)))
            return false;
        const uint32_t wrap = l32(r, st + 8), wb = l32(r, st + 0x2C);
        auto m = std::make_unique<May>();
        if (inflateInit2(&m->z, wrap == 0 ? -(int)wb : wrap == 1 ? (int)wb : wrap == 2 ? (int)wb + 16 : (int)wb + 32) != Z_OK)
            return false;
        g_may[st] = std::move(m); g_luong++;
        s32_(r, st, 18u); // LEN: dang chay
    }
    const auto it = g_may.find(st);
    if (it == g_may.end() || l32(r, st) != 18u)
        return false;
    const u64 t0 = armGetSystemTick();
    z_stream &z = it->second->z;
    static std::vector<uint8_t> bi, bo; // (dia chi la: qua bo dem, khong xay ra trong RAM thuong)
    const bool ti = nin && !ram(in, nin), to = nout && !ram(out, nout);
    if (ti || to) { static int n; if (n++ < 4) fprintf(stderr, "[nx_inflate] dia chi la in %x+%x out %x+%x\n", in, nin, out, nout); s32_(r, st, 27u); g_may.erase(it); v0 = (uint32_t)-3; return true; }
    z.next_in = r + (in & M); z.avail_in = nin; z.next_out = r + (out & M); z.avail_out = nout;
    const int k = inflate(&z, (int)flush);
    const uint32_t di = nin - z.avail_in, dx = nout - z.avail_out;
    s32_(r, strm, in + di); s32_(r, strm + 4, z.avail_in); s32_(r, strm + 0x10, out + dx); s32_(r, strm + 0x14, z.avail_out);
    s64_(r, strm + 8, l64(r, strm + 8) + di); s64_(r, strm + 0x18, l64(r, strm + 0x18) + dx); s64_(r, st + 0x20, l64(r, st + 0x20) + dx);
    if (l32(r, st + 8) != 0) { s64_(r, strm + 0x38, z.adler); s64_(r, st + 0x18, z.adler); }
    s32_(r, strm + 0x34, (uint32_t)z.data_type);
    if (k == Z_STREAM_END) { s32_(r, st, 26u); g_may.erase(it); }              // DONE
    else if (k == Z_DATA_ERROR || k == Z_MEM_ERROR || k == Z_STREAM_ERROR) { fprintf(stderr, "[nx_inflate] loi %d\n", k); s32_(r, st, 27u); g_may.erase(it); } // BAD
    v0 = (uint32_t)k;
    g_ra += dx; g_lan++; const u64 t1 = armGetSystemTick(); g_ns += armTicksToNs(t1 - t0);
    if (armTicksToNs(t1 - g_bao) > 5000000000ull) { g_bao = t1; fprintf(stderr, "[nx_inflate] %llu luong (%zu mo), %llu lan goi, %.1f MB ra, %.0f ms\n", (unsigned long long)g_luong, g_may.size(), (unsigned long long)g_lan, g_ra / 1048576.0, g_ns / 1e6); }
    return true;
}

bool ps2xLibrwDangGhi();   // cau noi librw dang ghi lai tung lan doc (model, phong, texture): khong duoc di tat
bool nxInflateThang(uint8_t *r, uint32_t strm, uint32_t &v0) { return !ps2xLibrwDangGhi() && nxInflate(r, strm, 0u, v0); }
// Doc vai byte tu luong RenderWare kieu "tuy bien" (4) dang giai nen (InflateReadTo 0x206680) khi bo dem vao con nhieu:
// mot man nap goi ~900.000 lan, moi lan qua 3 tang ham game. Tra ve so byte da doc (0: de duong cu lam het)
uint32_t nxDocNhanh(uint8_t *r, uint32_t stream, uint32_t buf, uint32_t len)
{
    if (len == 0 || len > 64u || ps2xLibrwDangGhi() || !ram(stream, 0x20) || l32(r, stream) != 4u || l32(r, stream + 0x10) != 0x206680u)
        return 0;
    const uint32_t zst = l32(r, stream + 0x1C), zs = zst + 0x2018u;
    if (!ram(zst, 0x2060) || !ram(buf, len))
        return 0;
    const uint32_t pos = l32(r, zst + 0x2008), held = l32(r, zst + 0x200C);
    if ((int32_t)held < 1024 || pos + held > 0x2000u || l64(r, zst + 0x2030) + len > (uint64_t)(int64_t)(int32_t)l32(r, zst + 0x2010))
        return 0;
    const uint32_t st = l32(r, zs + 0x24);
    if (!st || !ram(st, 0x50) || l32(r, st) != 18u)
        return 0; // (chua mo, hoac khong phai may cua minh)
    s32_(r, zs + 0x10, buf); s32_(r, zs + 0x14, len); s32_(r, zs, zst + pos + 8u); s32_(r, zs + 4, held);
    uint32_t v0 = 0;
    if (!nxInflate(r, zs, 0u, v0))
        return 0;
    const uint32_t con = l32(r, zs + 4), made = len - l32(r, zs + 0x14);
    s32_(r, zst + 0x200C, con); s32_(r, zst + 0x2008, pos + held - con);
    if (made) s32_(r, zst + 0x2014, l32(r, zst + 0x2014) + made);
    return made;
}
