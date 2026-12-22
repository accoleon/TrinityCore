"""log_counts.py SERVER.log FROM_LINE LETTERS PLAN MINUTES [regex] : the class scripts' debug lines a minute, with the talents (base) and with a batch off.
PLAN is the sides in letter order, comma separated."""
import collections as C, re, sys
f, frm, letters, plan, mins = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4].split(','), float(sys.argv[5])
want = re.compile(sys.argv[6]) if len(sys.argv) > 6 else None
side = {l: plan[i % len(plan)] for i, l in enumerate(letters)}; n = C.Counter(side.values())
bot = re.compile(r'(Viadok|Kukokarn|Tuflashor|Tretrarreis|Saedragliax)([a-l])\b')
T, ex = C.defaultdict(C.Counter), {}
for i, l in enumerate(open(f, errors='replace')):
    if i < frm or (want and not want.search(l)): continue
    m = bot.search(l)
    if not m: continue
    t = re.sub(r'^\S*\s*\S*\s*(DEBUG|TRACE|INFO)?\s*(\[[^]]*\])?\s*', '', l.strip()); k = m[1] + ' | ' + re.sub(r'-?\d[\d.,]*', '#', re.sub(bot, 'X', t))[:70]
    T[k][side[m[2]]] += 1; ex.setdefault(k, t[:200])
for k in sorted(T): print(k, {s: round(v / n[s] / mins, 2) for s, v in sorted(T[k].items(), key=lambda x: str(x))}, '\n       e.g.', ex[k])
