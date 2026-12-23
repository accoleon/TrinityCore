"""phases.py: the idle spans of 6 s and more of spans.py cut into what the party did: held for a member (`lead.regroup` holding until gathered or gave_up), `Dungeon.shelter` holding, seeking or in a shelter, before the pull is picked (else), and from the pick (`pull.pull` pulling) to the first creature fighting, with the pick's distance."""
import facts as X, collections as C, json, sqlite3, re, statistics as S
c = sqlite3.connect(f'file:{X.B.W}/raw/no.sqlite?mode=ro', uri=True); st = {}; ev = C.defaultdict(list)
for t, fe, ty, p in c.execute("select t,feature,type,payload from event where run_id=3 and subsystem='Group' order by t,id"):
    p = json.loads(p); g = p.get('group')
    if p.get('result') == 'running': st.setdefault(g, t)
    if g in st: ev[g[-1]].append(((t - st[g]) / 1000, fe, ty, p))
wind = C.defaultdict(list)
for t, p in c.execute("select t,payload from event where run_id=3 and subsystem='Dungeon' and feature='shelter' and type in ('leave','phase','target') order by t"):
    p = json.loads(p); g = p.get('group')
    if g in st: wind[g[-1]].append(((t - st[g]) / 1000, p.get('result'), p.get('why'), p.get('ms_until_wind', 0) / 1000, p.get('path_yd', 0), p.get('needed_ms', 0) / 1000))
tot = C.defaultdict(C.Counter); out = []
for l in open('../tables/spans.txt').read().split('idle spans of 6 s')[1].split('\n')[1:]:
    if not l: continue
    a = [x.strip() for x in l.split('|')]; key = a[0]; s = float(a[1]); n = float(a[2]); E = [e for e in ev[key[-1]] if s - 1 <= e[0] <= s + n + 1]; reg = [e for e in ev[key[-1]] if e[1:3] == ('lead', 'regroup') and e[0] <= s + n + 1]
    pick = next((e for e in reversed(E) if e[2] == 'pull' and e[3].get('result') == 'pulling'), None); p = min(max(pick[0], s), s + n) if pick else s + n
    held = 0; on = None; who = C.Counter(); prev = None
    for t, _, _, q in reg:
        if on is not None: a0, b0 = max(on[0], s), min(t, p); held += max(0, b0 - a0); who[on[1]] += max(0, b0 - a0)
        on = (t, re.sub(r"^'\w+' ", '', re.sub(r'\d+ yd', 'N yd', q.get('why') or '')) or q.get('hold')) if q.get('result') == 'holding' else None
    if on: held += max(0, p - max(on[0], s)); who[on[1]] += max(0, p - max(on[0], s))
    W = [w for w in wind[key[-1]] if s - 1 <= w[0] <= p]; sh = 0; since = None
    for w in W + [(p, 'end')]:
        if since is not None: sh += max(0, w[0] - since)
        since = w[0] if w[1] in ('hold', 'seek', 'picked') else None if w[1] != 'end' else since
    sh = min(sh, p - s - held); k = key; tot[k]['held in or for a shelter from the wind'] += sh; tot[k]['held for a member'] += held; tot[k]['from the pick to the fight'] += s + n - p; tot[k]['other time before the pick'] += p - s - held - sh
    first = C.Counter(f"{e[1]}.{e[2]}:{e[3].get('result') or e[3].get('phase') or e[3].get('hold') or ''}" for e in E if e[0] < p and e[1] not in ('follow',) and 'forces' not in e[2] and e[2] != 'capacity')
    out.append(f"{key} | {s:.0f} | {n:.0f} | held {held:.0f} ({', '.join('%s %.0f' % x for x in who.most_common(2) if x[1] >= 1)}) | shelter {sh:.0f}{' (' + ', '.join(sorted({w[2] for w in W if w[1] == 'hold' and w[2]})) + ')' if sh else ''} | other {p - s - held - sh:.0f} | pick to fight {s + n - p:.0f}{' over %.0f yd' % pick[3].get('target_yd', 0) if pick else ''} | {'; '.join('%s x%d' % x for x in first.most_common(7))}")
K = sorted(tot)
print('seconds of the idle spans of 6 s and more |', ' | '.join(K), '| sum')
for w in ('held for a member', 'held in or for a shelter from the wind', 'other time before the pick', 'from the pick to the fight'): print(w, '|', ' | '.join('%.0f' % tot[k][w] for k in K), '| %.0f' % sum(tot[k][w] for k in K))
print('\nkey | from s | seconds | parts | rows before the pick'); print('\n'.join(out))
