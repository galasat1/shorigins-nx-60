#!/usr/bin/env python3
"""va_them3012_ld.py [--tra] : SHO, phep kiem co VU (FMAC) dung long double. Tren PC Windows long double = double (8 byte);
tren aarch64 long double = quad 128 bit tinh bang PHAN MEM (__multf3, __addtf3, __extendsftf2...) -> cham. Doi thanh double.
Tich hai float (24 bit x 24 bit) dung tuyet doi trong double (53 bit); tong lam tron khong doi dau, khong thanh 0."""
import os, re, shutil, sys
D = os.path.expanduser('~/hoc/sho-native/runtime/core/'); B = '.bak-20261230ld'
for f in ('src/lib/vu0native/vu0_native_core.h', 'src/lib/vu/ps2_vu1_core.cpp', 'src/lib/vu/ps2_vu1_fast.h', 'include/runtime/ps2_vu1.h'):
    p = D + f
    if '--tra' in sys.argv:
        if os.path.exists(p + B): shutil.copy(p + B, p); os.utime(p); print('tra', f)
        continue
    if not os.path.exists(p + B): shutil.copy(p, p + B)
    s = open(p + B, encoding='utf-8').read(); n = s.count('long double')
    s = '\n'.join(re.sub(r'\b0\.0L\b', '0.0', l.replace('long double', 'double')) if not l.lstrip().startswith('//') else l for l in s.split('\n'))
    if s != open(p, encoding='utf-8').read(): open(p, 'w', encoding='utf-8', newline='').write(s)
    print('va', f, n)
