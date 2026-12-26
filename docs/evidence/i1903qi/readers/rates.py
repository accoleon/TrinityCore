#!/usr/bin/env python3
"""rates.py SURGE_TABLE ... - from surge.py's tables: the share of casts a dispel stopped and the 4 s windows with two or more hits per cast, by key: median, pooled."""
import re, sys, statistics as st
for path in sys.argv[1:]:
    for tag in ('log-', 'ours'):
        R = []
        for l in open(path):
            m = re.match(r'(\S+ \S+ i\d+|log-\d+)\s', l)
            if not m or (tag == 'log-') != l.startswith('log-') or '{' not in l: continue
            n = [float(x) for x in l[m.end():].split('{')[0].split()]
            e = dict(re.findall(r"'(\w+)': (\d+)", l)); k = sum(map(int, e.values()))
            if k and n[0]: R.append((int(e.get('self', 0))+int(e.get('other', 0)), k, n[13], n[0]))
        if R: print(f"{path.split('/')[-1]} {'logs' if tag == 'log-' else 'ours'}: {len(R)} keys, dispelled median {st.median(100*a/b for a, b, _, _ in R):.0f} pooled {100*sum(r[0] for r in R)/sum(r[1] for r in R):.0f} percent of casts; windows with 2+ hits a cast median {st.median(w/n for _, _, w, n in R):.2f} pooled {sum(r[2] for r in R)/sum(r[3] for r in R):.2f}")
