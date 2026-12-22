"""logs.py - the seven +24 logs: melee swings landed on members other than the tank, before The Hoardmonger's first hit, by creature and spec, and seconds after the creature's first contact"""
import collections as C, importlib.machinery, importlib.util, sys, json, glob
W = '/home/accoleon/wowmidnight/.claude/worktrees/mplus-refs-den/'; sys.path.insert(0, W + 'tools/mplus-compare')
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
HOARD = {241812, 248710, 261050}; tot = C.Counter(); allsec = 0; per = []
for f in sorted(glob.glob(W + 'docs/reference/mplus/den-of-nalorakk/*.json')):
    d = json.load(open(f))
    if d['mythic_level'] != 24: continue
    try:
        ref = mc.resolve_ref(f'{d["wcl"]["report"]}#{d["wcl"]["fight"]}', CACHE := globals().get('CACHE') or mc.WclCache(mc.runtime_root() / 'cache' / 'warcraftlogs') if hasattr(mc, 'WclCache') else None)
        pl = ref.players(); act, _ = ref.master(); ow = ref.owner(); taken = ref.events('DamageTaken', 'Friendlies', check=False)
        dd = ref.events('DamageDone', 'Friendlies', check=False) or []
    except (SystemExit, mc.Fail) as e: print(d['run_id'], 'no pages:', str(e)[:200]); continue
    gid = lambda i: act.get(i, {}).get('gameID')
    boss = min([ref.fs(e['timestamp']) for e in taken if gid(e.get('sourceID')) in HOARD] + [ref.fs(e['timestamp']) for e in dd if gid(e.get('targetID')) in HOARD], default=1e9)
    if not taken: print(d['run_id'], 'no DamageTaken'); continue
    t0 = ref.fs(taken[0]['timestamp']); end = min(boss, ref.fs(taken[-1]['timestamp'])); first = {}; tank = {i for i, p in pl.items() if p['role'] == 'tank'}
    tf = {}
    for e in dd:
        k = (e.get('targetID'), e.get('targetInstance')); s = ref.fs(e['timestamp']); first.setdefault(k, (s, pl.get(ow.get(e['sourceID'], e['sourceID']), {}).get('spec')))
        if e['sourceID'] in tank: tf.setdefault(k, s)
    n = av = tk = 0; by = C.Counter(); who = C.Counter(); un = 0; hits = []
    for e in taken:
        s = ref.fs(e['timestamp'])
        if e.get('abilityGameID') != 1 or s > end or e.get('targetID') not in pl or gid(e.get('sourceID')) is None: continue
        ok = (e.get('amount', 0) + e.get('absorbed', 0)) > 0
        if e['targetID'] in tank: tk += ok; continue
        if not ok: av += 1; continue
        n += 1; k = (e['sourceID'], e.get('sourceInstance')); by[gid(e['sourceID'])] += 1; who[pl[e['targetID']]['spec']] += 1; tot[gid(e['sourceID'])] += 1
        t1 = tf.get(k); fr = first.get(k); un += t1 is None or t1 > s
        hits.append((round(s), pl[e['targetID']]['spec'].split('-')[0], gid(e['sourceID']), e.get('amount', 0) + e.get('absorbed', 0), 'tank struck %.1f s before' % (s - t1) if t1 is not None and t1 <= s else 'no tank hit', 'first by %s %.1f s before' % (fr[1], s - fr[0]) if fr else '-'))
    m = (end - t0) / 60; allsec += m; per.append((n / m, n, m))
    print(f"{d['run_id']} {m:.1f} minutes, boss at {boss:.0f}: landed on others {n} ({n/m:.2f} a minute), avoided {av}, on the tank {tk} ({tk/m:.1f} a minute); without a tank hit {un}; {by.most_common(8)} {who.most_common()}")
    for h in hits[:60]: print('    ', *h)
print('all', sum(x[1] for x in per), f'{sum(x[1] for x in per)/max(allsec,1e-9):.2f} a minute; median {sorted(x[0] for x in per)[len(per)//2] if per else 0:.2f}', tot.most_common())
