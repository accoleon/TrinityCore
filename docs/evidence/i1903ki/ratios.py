"""Staged hits over attack power and Versatility beside the logged ones, and the pairs that must be exact.  usage: ratios.py bots-events.sqlite RUN_ID NAME_SUFFIX"""
import sqlite3, json, sys, bisect, collections as C, statistics as st
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True); run = int(sys.argv[2]); suf = sys.argv[3]
REF = {450617: .912, 451250: .50, 325153: 4.70, 388867: .371, 1262765: 2.52, 1262159: 2.39, 148187: .147, 121253: None, 205523: None}
bots = {g: n for g, n in db.execute('select guid, name from bot') if n.startswith('Br') and n.endswith(suf)}
R, CP, EH, KEG = C.defaultdict(list), [], [], []
for g, n in bots.items():
    ev = [(t, f, ty, json.loads(p)) for t, f, ty, p in db.execute("select t, feature, type, payload from event where run_id=? and guid=? and subsystem='Combat' and feature in ('damage','heal') and type in ('done','white') order by t, id", (run, g))]
    w = [(t, p['ap'] * (1 + p['vers_pct'] / 100)) for t, f, ty, p in ev if ty == 'white']; wt = [x[0] for x in w]
    if not w: continue
    d = [(t, p) for t, f, ty, p in ev if f == 'damage' and ty == 'done']
    for i, (t, p) in enumerate(d):
        s = p['spell']; a = w[max(0, bisect.bisect_right(wt, t) - 1)][1]
        if s in REF and not p['crit']: R[s].append(p['amount'] / a)
        if s == 386959:
            k = [q['amount'] for u, q in d[max(0, i - 20):i + 5] if q['spell'] in (205523, 107270) and u // 5 == t // 5 and q['target_guid'] == p['target_guid']]
            if k: CP.append(p['amount'] / k[-1] / (1 if not p['crit'] else 2))
    h = [(t, p) for t, f, ty, p in ev if f == 'heal' and ty == 'done']
    for t, p in d:
        if p['spell'] == 115129:
            x = [q for u, q in h if abs(u - t) <= 400 and q['spell'] in (322101, 124507)]
            if x: EH.append((n, p['crit'], len(x) - 1, round(p['amount'] / sum(q['amount'] + (q.get('over') or q.get('overheal') or 0) for q in x), 4)))
q = lambda v: [round(x, 3) for x in st.quantiles(v, n=5)] if len(v) > 5 else [round(x, 3) for x in v]
for s, v in R.items(): print(s, 'hits', len(v), 'over attack power', q(v), 'logged', REF[s])
print('Charred Passions over its kick', q(CP)); print('Expel Harm damage over all it healed (bot, crit, spheres, share)', EH[:12])
RS, POOL, OX = C.defaultdict(list), C.defaultdict(list), C.defaultdict(lambda: C.defaultdict(list))
for g, n in bots.items():
    ev = [(t, f, ty, json.loads(p)) for t, f, ty, p in db.execute("select t, feature, type, payload from event where run_id=? and guid=? and subsystem='Combat' and feature in ('damage','heal') and type in ('done','white','taken','stagger_cleared') order by t, id", (run, g))]
    a = tick = None; hp = 1
    for t, f, ty, p in ev:
        if ty == 'white': a = p['ap'] * (1 + p['vers_pct'] / 100)
        elif f == 'heal' and p['spell'] == 1241109 and a and not p['crit']: RS[n].append(p['amount'] / a / (1 + .8 * (1 - (p['target_hp'] - p['effective']) / p['target_max_hp'])))
        elif ty == 'taken' and p['spell'] == 124255: tick = (t, p['original'])
        elif ty == 'stagger_cleared' and p['spell'] == 119582 and tick and t - tick[0] < 300 and p['pool_before'] > 20000: POOL[n].append(p['pool_before'] / tick[1])
        elif ty == 'taken' and p['spell'] == 0 and p.get('original') and p.get('staggered'):
            b = p['damage'] + p['absorbed']; sh = p['staggered'] / b if b else 0; before = p['hp'] + p['damage']
            if 0 < sh < 1: OX[n][b > .6 * before].append(sh / (1 - sh))
print("Niuzao's Resolve a tick over attack power, missing health taken out", {n: q(v) for n, v in RS.items()})
print('Stagger pool over the last tick at a Purifying Brew', {n: q(v) for n, v in POOL.items()})
print('staggered over the rest, hit above 60 percent of current health or below', {n: {k: (len(x), round(st.median(x), 2)) for k, x in v.items()} for n, v in OX.items()})
