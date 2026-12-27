#!/usr/bin/env python3
"""analyze.py DIR BINARY [--from MS --to MS] [--tree N] : shares of a prof.raw below Map::Update for dungeon maps."""
import argparse, bisect, collections, re, subprocess, sys
import numpy as np
ap = argparse.ArgumentParser(); ap.add_argument('dir'); ap.add_argument('bin'); ap.add_argument('--start', type=int, default=0); ap.add_argument('--end', type=int, default=1<<62)
ap.add_argument('--under', default='Map::Update(unsigned int)'); ap.add_argument('--top', type=int, default=45); ap.add_argument('--callers'); ap.add_argument('--kids'); a = ap.parse_args()
raw = np.fromfile(a.dir + '/prof.raw', dtype=np.uint64)
maps = []
for l in open(a.dir + '/prof.maps'):
    p = l.split()
    lo, hi = (int(x, 16) for x in p[0].split('-'))
    if 'x' in p[1]: maps.append((lo, hi, int(p[2], 16), p[5] if len(p) > 5 else '[anon]'))
maps.sort(); los = [m[0] for m in maps]
base = min(int(l.split('-')[0], 16) for l in open(a.dir + '/prof.maps') if 'worldserver' in l)
cache_nm = a.bin + '.nm'
try: nm = open(cache_nm).read()
except OSError:
    nm = subprocess.run(['nm', '-C', '--defined-only', '-n', a.bin], capture_output=True, text=True).stdout
    try: open(cache_nm, 'w').write(nm)
    except OSError: pass
addrs, names = [], []
for l in nm.splitlines():
    p = l.split(' ', 2)
    if len(p) == 3 and p[1] in 'tTwW': addrs.append(int(p[0], 16)); names.append(p[2])
memo = {}
def sym(pc, leaf):
    if not leaf: pc -= 1
    if pc in memo: return memo[pc]
    i = bisect.bisect_right(los, pc) - 1
    if i < 0 or pc >= maps[i][1]: s = '[unknown]'
    elif 'worldserver' in maps[i][3]:
        j = bisect.bisect_right(addrs, pc - base) - 1; s = names[j] if j >= 0 else '?'
    else: s = '[' + maps[i][3].rsplit('/', 1)[-1] + ']'
    memo[pc] = s; return s
i = 0; stacks = collections.Counter(); total = 0; persec = collections.Counter()
R = raw.tolist()
while i + 2 <= len(R):
    n = R[i] >> 32; t = R[i+1]
    if n == 0 or i + 2 + n > len(R): break
    if a.start <= t < a.end:
        stacks[tuple(R[i+2:i+2+n])] += 1; total += 1
    i += 2 + n
sel = collections.Counter()
for st, c in stacks.items():
    names_ = [sym(p, k == 0) for k, p in enumerate(st)][::-1]
    if a.under in names_: sel[tuple(names_[names_.index(a.under):])] += c
N = sum(sel.values()); print(f'samples {total}, under {a.under}: {N}')
if a.kids or a.callers:
    pat = a.kids or a.callers; cnt = collections.Counter(); m = 0
    for st, c in sel.items():
        for k, s in enumerate(st):
            if pat in s:
                m += c
                if a.kids: cnt[st[k+1] if k+1 < len(st) else '(self)'] += c
                else: cnt[st[k-1] if k else '-'] += c
                break
    print(pat, m, f'{100*m/N:.2f}%')
    for s, c in cnt.most_common(a.top): print(f'{100*c/N:6.2f}  {s[:150]}')
    sys.exit()
inc, exc = collections.Counter(), collections.Counter()
for st, c in sel.items():
    exc[st[-1]] += c
    for s in set(st): inc[s] += c
print('--- inclusive'); [print(f'{100*c/N:6.2f}  {s[:150]}') for s, c in inc.most_common(a.top*2)]
print('--- exclusive'); [print(f'{100*c/N:6.2f}  {s[:150]}') for s, c in exc.most_common(a.top)]
