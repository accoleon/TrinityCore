"""Fight size per party/picker from a pulls.sql '== per pull' section (fixed-width columns)."""
import sys, statistics as st, collections
lines = open(sys.argv[1]).read().split('\n')
i = next(k for k, l in enumerate(lines) if l.startswith('== per pull'))
hdr, dash = lines[i+1], lines[i+2]
spans = []; p = 0
for part in dash.split(' '):
    if part: spans.append((p, p+len(part)))
    p += len(part)+1
names = [hdr[a:b].strip() for a, b in spans]
rows = []
for l in lines[i+3:]:
    if not l.startswith('Party'): break
    rows.append({n: l[a:b].strip() for n, (a, b) in zip(names, spans)})
def rep(label, rs):
    rs = [r for r in rs if r['max_att_posture'] not in ('', '0')]
    if not rs: print(label, 'none'); return
    a = sorted(int(r['max_att_posture']) for r in rs); pk = [int(r['pack']) for r in rs]
    p90 = a[min(len(a)-1, int(0.9*len(a)))]
    print(f"{label}: fights {len(a)} median_att {st.median(a)} median_pack {st.median(pk)} p90 {p90} max {a[-1]} 6plus {sum(x>=6 for x in a)} deaths {sum(int(r['deaths'] or 0) for r in rs)}")
groups = sorted({r['g'] for r in rows})
for g in groups: rep(g, [r for r in rows if r['g'] == g])
rep('pooled', rows)
rep('pooled picker=engaged', [r for r in rows if r['picker'] == 'engaged'])
rep('pooled other pickers', [r for r in rows if r['picker'] != 'engaged'])
