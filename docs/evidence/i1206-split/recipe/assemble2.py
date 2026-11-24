#!/usr/bin/env python3
"""assemble2.py GENDIR OUTDIR FILES HDRNAME GUARD DESCFILE: write the parts and the internal header.
GENDIR/<stem>.includes (optional) overrides the include list of a part; GENDIR/header.includes the header's."""
import sys, os, json, re
G, OUT, FILES, HDR, GUARD, DESC = sys.argv[1:7]
FILES = FILES.split(','); desc = json.load(open(DESC))
lic = open(f'{G}/license.txt').read()
inc = open(f'{G}/includes.txt').read()
hinc = open(f'{G}/header.includes').read()
header = (lic + '// ' + desc['header'] + '\n\n#ifndef ' + GUARD + '\n#define ' + GUARD + '\n\n' + hinc +
          open(f'{G}/header.body').read() + '\n#endif // ' + GUARD + '\n')
open(f'{OUT}/{HDR}', 'w').write(header)
for p in FILES:
    body = open(f'{G}/{p}.body').read()
    pinc = open(f'{G}/{p}.includes').read() if os.path.exists(f'{G}/{p}.includes') else inc
    macros = open(f'{G}/macros.txt').read()
    names = re.findall(r'#define (\w+)', macros)
    if not any(re.search(r'\b' + n + r'\b', body) for n in names if not n.startswith('__')): macros = ''
    out = lic + '// ' + desc[p] + '\n\n' + pinc + (macros + '\n' if macros else '') + f'#include "{HDR}"\n\nusing namespace {desc["ns"]};\n\n' + body
    open(f'{OUT}/{p}.cpp', 'w').write(out)
print('ok')
