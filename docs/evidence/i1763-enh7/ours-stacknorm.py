#!/usr/bin/env python3
"""Ours: Surging Bolt 458267 and Tremor 455622 post/AP divided by the Totemic Rebound multiplier on the same dmgcalc line
(458269:l<x>, 1 + 0.1 x stacks), the stack count distribution, and the Crash Lightning discharge 195592 post/AP per
application count (post/AP rounded to a multiple of the one-application level). args: dmgcalc log, bot names (comma)."""
import gzip, re, statistics as st, sys, collections
path, names = sys.argv[1], set(sys.argv[2].split(','))
opener = gzip.open if path.endswith('.gz') else open
r = collections.defaultdict(list); stacks = collections.defaultdict(collections.Counter); cl = []
for line in opener(path, 'rt'):
    m = re.search(r'DmgDone caster \d+ owner (\S+) spell (\d+) eff 0 .* ap (\d+) .* post (\d+) .*mods\[(.*)\]', line)
    if not m or m.group(1) not in names or not int(m.group(3)):
        continue
    s, ap, post, mods = int(m.group(2)), int(m.group(3)), int(m.group(4)), m.group(5)
    if s in (458267, 455622):
        t = re.search(r'458269:l([\d.]+)', mods); mul = float(t.group(1)) if t else 1.0
        stacks[s][round((mul - 1) * 10)] += 1
        r[s].append(post / ap / mul)
    elif s == 195592:
        cl.append(post / ap)
retail = {458267: 7.82, 455622: 4.59}
for s in r:
    print(f"{s}: n {len(r[s])}, per AP / Totemic Rebound multiplier median {st.median(r[s]):.2f}, retail {retail[s]:.2f}, ratio {st.median(r[s])/retail[s]:.2f}; stacks {sorted(stacks[s].items())}")
if cl:
    base = st.median(sorted(cl)[:max(1, len(cl)//3)])
    apps = collections.Counter(max(1, round(x / base)) for x in cl)
    per = [x / max(1, round(x / base)) for x in cl]
    print(f"195592: n {len(cl)}, applications {sorted(apps.items())}, per AP per application median {st.median(per):.2f} (retail 3.71-3.90)")
