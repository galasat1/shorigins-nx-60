# MAKO Scaler (GPL-3.0-or-later, github.com/eugeniosegala/MAKO, ban "fast" cua renut) thay EASU + RCAS cua SH Origins: 1 luot, ve ngay trong buoc dan anh. NX_MAKO=0 = FSR nhu cu.
import os
p = os.path.expanduser('~/hoc/sho-native/runtime/core/src/lib/ps2_runtime.cpp'); s = open(p, encoding='utf-8').read()
if 'kMakoNx' in s: print('mako co san'); raise SystemExit
def d(a, b, n=1):
    global s
    assert s.count(a) == n, (s.count(a), a); s = s.replace(a, b)
M = r'''        static const char *kMakoNx = R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec2 uSize;
out vec4 finalColor;
float mkL(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
vec4 mkW(float f)
{
    float f2 = f * f, f3 = f2 * f;
    return vec4(0.8 * (-f + 2.0 * f2 - f3), 1.0 - 2.2 * f2 + 1.2 * f3, 0.8 * f + 1.4 * f2 - 1.2 * f3, 0.8 * (f3 - f2));
}
vec3 mkS(float x, float y) { return textureLod(texture0, clamp(vec2(x, y), 0.5 / uSize, vec2(1.0) - 0.5 / uSize), 0.0).rgb; }
void main()
{
    vec2 pos = fragTexCoord * uSize - 0.5, bf = floor(pos), fr = pos - bf;
    ivec2 b = ivec2(bf), mx = ivec2(uSize) - 1, c0 = clamp(b, ivec2(0), mx), c1 = clamp(b + 1, ivec2(0), mx);
    vec3 t00 = texelFetch(texture0, c0, 0).rgb, t10 = texelFetch(texture0, ivec2(c1.x, c0.y), 0).rgb;
    vec3 t01 = texelFetch(texture0, ivec2(c0.x, c1.y), 0).rgb, t11 = texelFetch(texture0, c1, 0).rgb;
    vec3 lmin = min(min(t00, t10), min(t01, t11)), lmax = max(max(t00, t10), max(t01, t11)), rg = lmax - lmin;
    vec3 bil = mix(mix(t00, t10, fr.x), mix(t01, t11, fr.x), fr.y), aC = bil;
    if (max(max(rg.r, rg.g), rg.b) >= 0.03125)
    {
        vec4 wx = mkW(fr.x), wy = mkW(fr.y);
        vec3 hw = vec3(wx.x, wx.y + wx.z, wx.w), vw = vec3(wy.x, wy.y + wy.z, wy.w);
        float tx = wx.z / hw.y, ty = wy.z / vw.y;
        vec3 hc = (vec3(bf.x - 1.0, bf.x + tx, bf.x + 2.0) + 0.5) / uSize.x, vc = (vec3(bf.y - 1.0, bf.y + ty, bf.y + 2.0) + 0.5) / uSize.y;
        vec3 r = mix(mix(t00, t10, tx), mix(t01, t11, tx), ty) * (hw.y * vw.y);
        r += mkS(hc.x, vc.x) * (hw.x * vw.x) + mkS(hc.y, vc.x) * (hw.y * vw.x) + mkS(hc.z, vc.x) * (hw.z * vw.x);
        r += mkS(hc.x, vc.y) * (hw.x * vw.y) + mkS(hc.z, vc.y) * (hw.z * vw.y);
        r += mkS(hc.x, vc.z) * (hw.x * vw.z) + mkS(hc.y, vc.z) * (hw.y * vw.z) + mkS(hc.z, vc.z) * (hw.z * vw.z);
        r = clamp(r, lmin, lmax);
        float l00 = mkL(t00), l10 = mkL(t10), l01 = mkL(t01), l11 = mkL(t11);
        float ct = max(max(l00, l10), max(l01, l11)) - min(min(l00, l10), min(l01, l11)), rk = smoothstep(0.06, 0.30, ct);
        vec3 base = mix(r, bil, rk * 0.22), av = 0.25 * (t00 + t10 + t01 + t11);
        float he = abs(l10 - l00) + abs(l11 - l01), ve = abs(l01 - l00) + abs(l11 - l10), cf = abs(he - ve) / (he + ve + 0.0001);
        float ev = 3.0 * (0.02 + ct * 0.08);
        aC = clamp(base + (base - av) * (3.0 * 0.8 * mix(0.18, 0.32, cf) * mix(1.0, 0.55, rk)), lmin - ev, lmax + ev);
    }
    vec3 min4 = vec3(0.0), max4 = vec3(1.0);
    float aW = 1.0;
    finalColor = vec4(min(max4, max(min4, aC / aW)), 1.0);
}
)GLSL";
'''
d('        g_easuSrc8004 = kEasu; // port 8004', M + '        if (nxMako()) kEasu = kMakoNx;\n        std::fprintf(stderr, "[nx] upscale: %s\\n", nxMako() ? "MAKO 0,8 (1 luot, trong buoc dan anh)" : "FSR");\n        g_easuSrc8004 = kEasu; // port 8004')
d('    const char *g_easuSrc8004 = NULL,', '    bool nxMako() { static const bool v = [] { const char *e = std::getenv("NX_MAKO"); return !(e && *e == \'0\'); }(); return v; }\n    const char *g_easuSrc8004 = NULL,')
d('            const int m = paste8004Mode(std::getenv("PS2X_8000_SHARP") != nullptr ||', '            const int m = paste8004Mode(nxMako() ? 0 : std::getenv("PS2X_8000_SHARP") != nullptr ||')
d('            const bool rcas = std::getenv("PS2X_8000_SHARP") != nullptr ||', '            const bool rcas = nxMako() ? false : std::getenv("PS2X_8000_SHARP") != nullptr ||')
open(p, 'w', encoding='utf-8').write(s); print('va mako')
