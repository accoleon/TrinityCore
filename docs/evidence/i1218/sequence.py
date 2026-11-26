#!/usr/bin/env python3
"""Per-bot Divine Purpose sequence check (item 1218). Usage: sequence.py Server.log
After every 408459 roll 'proc yes' for a bot: 408458 must be applied; the bot's next roll line must show 'paid 0 (free yes)';
no 'removed' line of that bot may fall between the proc and that next roll except remove mode 5 (expire). Reports FV 383328 and
Hammer of Light 427453 procs separately, the roll count and the binomial (Wilson) 95% interval, 'kept on spell 429826' count, 223819."""
import re, sys, math
from collections import defaultdict
roll = re.compile(r'Divine Purpose 408459: (\w+) spell (\d+) paid (\d+) \(free (yes|no)\) proc (yes|no)')
buff = re.compile(r'Divine Purpose buff 408458: (\w+) (applied|removed|kept on spell (\d+))(?: \(mode (\d+)\))?')
ev = []
text = open(sys.argv[1], errors='replace').read().splitlines()
for n, l in enumerate(text, 1):
    m = roll.search(l)
    if m: ev.append((n, 'roll', m.group(1), m.group(2), int(m.group(3)), m.group(4), m.group(5), l)); continue
    m = buff.search(l)
    if m: ev.append((n, 'buff', m.group(1), m.group(2).split()[0], m.group(3), m.group(4), l))
rolls = [e for e in ev if e[1] == 'roll']
yes = [e for e in rolls if e[6] == 'yes']
N, k = len(rolls), len(yes); p = k / N; z = 1.96
c = (p + z*z/(2*N)) / (1 + z*z/N); h = z*math.sqrt(p*(1-p)/N + z*z/(4*N*N)) / (1 + z*z/N)
print(f"(a) rolls {N}, proc yes {k} = {100*p:.1f}%, Wilson 95% interval {100*(c-h):.1f}-{100*(c+h):.1f}%")
bybot = defaultdict(list)
for i, e in enumerate(ev): bybot[e[2]].append(i)
res = defaultdict(lambda: [0, 0, 0, 0, 0])  # procs, applied, next pays 0 free yes, removed between (non-expire), exceptions
fails = []; exc = []
for b, idx in bybot.items():
    for j, i in enumerate(idx):
        e = ev[i]
        if e[1] != 'roll' or e[6] != 'yes': continue
        r = res[e[3]]; r[0] += 1
        rest = [ev[x] for x in idx[j+1:]]
        nxt_roll = next((x for x in rest if x[1] == 'roll'), None)
        between = []
        for x in rest:
            if x is nxt_roll: break
            between.append(x)
        bf = [x for x in between if x[1] == 'buff']
        # a proc rolled by a free spender (paid 0, free yes) first consumes the old charge (removed, mode 1) then applies the new one
        if e[5] == 'yes' and len(bf) >= 2 and bf[0][3] == 'removed' and bf[1][3] == 'applied': bf = bf[1:]
        if bf and bf[0][3] == 'applied': r[1] += 1
        else: fails.append(f"(b) no 408458 applied after line {e[0]}: {e[7]}")
        rem = [x for x in bf if x[3] == 'removed']
        bad = [x for x in rem if x[5] != '5']
        ok = nxt_roll and nxt_roll[4] == 0 and nxt_roll[5] == 'yes'
        if ok: r[2] += 1
        if bad: r[3] += 1
        if not ok or bad:
            r[4] += 1
            exc.append(f"  {e[3]} proc line {e[0]} ({b}); next roll line {nxt_roll[0] if nxt_roll else None}: {nxt_roll[7].split('DEBUG')[-1] if nxt_roll else 'none'}; between: "
                       + ", ".join(f"{x[0]}:{x[3]}{'(mode '+x[5]+')' if x[5] else ''}{' '+x[4] if x[4] else ''}" for x in bf))
names = {'383328': 'Final Verdict 383328', '427453': 'Hammer of Light 427453', '53385': 'Divine Storm 53385'}
for s, r in sorted(res.items()):
    print(f"(b/c/d) {names.get(s, s)}: procs {r[0]}, 408458 applied {r[1]}, next roll paid 0 (free yes) {r[2]}, removed-before-next-roll(non-expire) {r[3]}, exceptions {r[4]}")
print("exceptions:" if exc else "exceptions: none"); [print(x) for x in exc]
[print(f) for f in fails]
kept = sum(1 for e in ev if e[1]=='buff' and e[3]=='kept' and e[4]=='429826')
print(f"(d) 'kept on spell 429826' lines: {kept}")
print(f"(e) 223819 lines: {sum('223819' in l for l in text)}")
