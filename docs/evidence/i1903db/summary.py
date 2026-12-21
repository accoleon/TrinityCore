"""Per-party summary of a capacity2.py output: +24 wipes (mean, median, max), route pull at 30 min, deaths and killers."""
import sys, statistics as st, collections, re
txt = open(sys.argv[1]).read()
sec = txt.split('## Per party')[1].split('\n## ')[0]
w = []; rp = collections.Counter(); where = collections.Counter()
for line in sec.splitlines():
    c = [x.strip() for x in line.split('|')]
    if len(c) > 6 and c[2] == '24':
        w.append(int(c[3])); rp[c[5]] += 1
        for x in c[4].split():
            where[x.split('@')[1]] += 1
print(f"+24 parties {len(w)}: wipes {sum(w)}, per party mean {st.mean(w):.2f} median {st.median(w)} max {max(w)}; where (route pull: wipes) {dict(sorted(where.items(), key=lambda kv: float(kv[0])))}; route pull at 30 min {dict(rp)}")
d = txt.split('## Deaths')[1].split('\n## ')[0]
k = collections.Counter(); tot = 0
for line in d.splitlines():
    c = [x.strip() for x in line.split('|')]
    if len(c) == 5 and c[3].isdigit():
        k[c[1]] += int(c[3]); tot += int(c[3])
print(f"deaths {tot}; by killer {k.most_common(6)}")
