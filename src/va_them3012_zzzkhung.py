#!/usr/bin/env python3
"""va_them3012_zzzkhung.py : SHO giam khung khi nap
1) moi file mo de doc co bo dem 32 KB (newlib mac dinh 1 KB: phim, chu, anh doc hang nghin lan nho). Tat: NX_DEM=0
2) sho_pc.ini giu trong RAM, chi hoi lai the khi file doi (hoi gio sua nhieu nhat 5 giay mot lan)."""
import os, shutil, sys
H = os.path.expanduser('~/'); B = '.bak-20261230kh'; D = 'NX_KHUNG_3012'
def va(f, *cap):
    p = H + f; s = open(p, encoding='utf-8').read()
    if D in s: print('da co', f); return
    if not os.path.exists(p + B): shutil.copy(p, p + B)
    for a, b in cap:
        assert s.count(a) == 1, (f, s.count(a), a); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='').write(s); print('va', f)
va('sho_nx/proj/CMakeLists.txt', ('target_link_options(sho PRIVATE -Wl,--wrap=pthread_detach', 'target_link_options(sho PRIVATE -Wl,--wrap=fopen) # NX_KHUNG_3012\ntarget_link_options(sho PRIVATE -Wl,--wrap=pthread_detach'))
va('sho_nx/proj/nx/nx_wrap.c', ('int __wrap_pthread_detach(', '''/* NX_KHUNG_3012 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
FILE *__real_fopen(const char *p, const char *m);
FILE *__wrap_fopen(const char *p, const char *m) {
    static int bat = -1; if (bat < 0) { const char *e = getenv("NX_DEM"); bat = !(e && *e == '0'); }
    FILE *f = __real_fopen(p, m);
    if (f && bat && m[0] == 'r' && !strchr(m, '+')) setvbuf(f, NULL, _IOFBF, 32768);
    return f;
}
int __wrap_pthread_detach('''))
va('hoc/sho-native/runtime/core/src/lib/ps2x_isopick.cpp', ('''std::string ps2xIniGet(const fs::path &ini, const std::string &key)
{
    std::ifstream in(ini);
''', '''#if defined(__SWITCH__) // NX_KHUNG_3012
#include <chrono>
#include <map>
#include <mutex>
#include <sstream>
namespace
{
    struct NxIni { std::string chu; fs::file_time_type gio{}; uintmax_t co = 0; std::chrono::steady_clock::time_point hoi{}; bool co_san = false; };
    std::mutex s_nxIniKhoa;
    std::map<std::string, NxIni> s_nxIni;
}
static void nxIniQuen() { std::lock_guard<std::mutex> k(s_nxIniKhoa); s_nxIni.clear(); }
static std::string nxIniChu(const fs::path &ini)
{
    std::lock_guard<std::mutex> k(s_nxIniKhoa);
    NxIni &n = s_nxIni[ini.string()];
    const auto t = std::chrono::steady_clock::now();
    if (n.co_san && t - n.hoi < std::chrono::seconds(5))
        return n.chu;
    n.hoi = t;
    std::error_code e1, e2;
    const auto gio = fs::last_write_time(ini, e1);
    const auto co = fs::file_size(ini, e2);
    if (n.co_san && !e1 && !e2 && gio == n.gio && co == n.co)
        return n.chu;
    std::ifstream in(ini, std::ios::binary);
    std::ostringstream o;
    if (in)
        o << in.rdbuf();
    n.chu = o.str();
    n.gio = gio, n.co = co, n.co_san = true;
    return n.chu;
}
#else
static void nxIniQuen() {}
#endif

std::string ps2xIniGet(const fs::path &ini, const std::string &key)
{
#if defined(__SWITCH__)
    std::istringstream in(nxIniChu(ini));
#else
    std::ifstream in(ini);
#endif
'''), ('''void ps2xIniSet(const fs::path &ini, const std::string &key, const std::string &value)
{
''', '''void ps2xIniSet(const fs::path &ini, const std::string &key, const std::string &value)
{
    struct NxQuen { ~NxQuen() { nxIniQuen(); } } nxQuen;
'''))
