#!/usr/bin/env python3
"""load.py OUT.pkl DB:RUN ...: damage net of absorbs on both sides (our damage.done rows hold no absorbed part); two logs of the group (26968381 +24, 22980036 +21) and every key of the archives in one shape.
S[label] = dict(lv, end s, boss [(entry, first hit, last hit)], d [(t, spec, spell, amount, crit, target, target entry, killed, pet entry)], c {spec: [(t, spell)]}, k [(t, creature, member spec)] hits a creature deals,
dead [(spec, from, to)], pos {spec: [(t, x, y)]}).  Seconds from the key's start (logs: 7.1 s before the fight's, ref.py of i1903po)."""
import sys, os, json, pickle, importlib.machinery, importlib.util, collections as C
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight'); sys.path[:0] = [str(ROOT / 'tools/lib'), str(ROOT / 'dev-tools/wowdb2')]
l = importlib.machinery.SourceFileLoader('mpc', str(ROOT / 'tools/mplus-compare/mplus-compare')); s = importlib.util.spec_from_loader('mpc', l); mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
BOSS = (241812, 244100, 246404); short = lambda s: s.split('-')[1]; S = {}
def bosses(d): return [(b, min(x[0] for x in d if x[6] == b), max(x[0] for x in d if x[6] == b)) for b in BOSS if any(x[6] == b for x in d)]
cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')
for rid, lv in (('26968381', 24), ('22980036', 21)):
    r = mpc.resolve_ref(rid, cache); pl = r.players(); own = r.owner(); act, names = r.master(); f = lambda e: r.fs(e['timestamp']) - 7.1; d = []; k = []
    key = lambda e, a: f"{e[a + 'ID']}.{e.get(a + 'Instance', 0)}"
    for e in mpc.ref_damage_events(r, 0, 1e9):
        if e['type'] != 'damage' or e.get('targetID') in pl or e.get('targetID') in own: continue
        src = e.get('sourceID'); o = src if src in pl else own.get(src)
        if o in pl: d.append((f(e), short(pl[o]['spec']), e['abilityGameID'] if e['abilityGameID'] != 1 else 0, e.get('amount', 0), e.get('hitType') == 2, key(e, 'target'), act.get(e['targetID'], {}).get('gameID', 0), bool(e.get('overkill')), act.get(src, {}).get('gameID', 0) if src != o else 0))
    for e in r.events('DamageTaken'):
        if e['type'] == 'damage' and e.get('targetID') in pl and e.get('sourceID') not in pl and act.get(e.get('sourceID'), {}).get('gameID'): k.append((f(e), key(e, 'source'), short(pl[e['targetID']]['spec'])))
    c = {short(pl[i]['spec']): sorted((t - 7.1, x) for t, x, _, _ in v) for i, v in mpc.ref_player_casts(r, 0, 1e9).items() if i in pl}
    P = r.positions(); pos = {short(p['spec']): [(v[0] - 7.1, v[2], -v[1]) for v in P.get(f'{i}.0', [])] for i, p in pl.items()}
    S[rid] = dict(lv=lv, end=max(x[0] for x in d), boss=bosses(d), d=d, c=c, k=k, dead=[], pos=pos, names=names); print(rid, S[rid]['end'], S[rid]['boss'], {a: len(b) for a, b in c.items()}, flush=True)
for a in sys.argv[2:]:
    db, run = a.rsplit(':', 1); O = mpc.Ours(a); tag = os.path.basename(db)[:2]
    for P in O.parties():
        f = lambda t: (t - P.start) / 1000; d = []; k = []; c = {}; dead = []; pos = {}; end = P.last
        for t, _, p in O.rows(list(P.members), 'run', 'keystone_complete', P.start, P.last, P.run): end = min(end, t)
        end = min(end, P.start + 2500000)
        for g, m in P.members.items():
            sp = short(m['spec'])
            for t, _, p in O.rows([g], 'damage', 'done', P.start, end, P.run):
                if p.get('target_entry') and not p.get('reflected'): d.append((f(t), sp, p.get('spell') or 0, p.get('amount') or 0, bool(p.get('crit')), p.get('target_guid'), p['target_entry'], bool(p.get('killed')), p.get('source_entry') or 0))
            for t, _, p in O.rows([g], 'damage', 'taken', P.start, end, P.run):
                if (p.get('source_entry') or 0) > 200000: k.append((f(t), p.get('source_guid'), sp))
            c[sp] = sorted((f(t), x) for t, x, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, end, ('rotation', 'heal', 'cooldown', 'kick'))))
            dd = [f(t) for t, _, p in O.rows([g], 'death', 'died', P.start, end, P.run)]; up = [f(t) for t, _, p in O.rows([g], 'death', 'revived', P.start, end, P.run)]
            dead += [(sp, x, min([u for u in up if u > x], default=f(end))) for x in dd]
            pos[sp] = [(f(t), x, y) for t, x, y in O.q("select t,x,y from event where run_id=? and guid=? and t between ? and ? and x is not null order by t", P.run, g, P.start, end)]
        d.sort(key=lambda x: x[0]); n = tag + P.members[next(iter(P.members))]['name'][-2:]; S[n] = dict(lv=P.level, end=f(end), boss=bosses(d), d=d, c=c, k=k, dead=dead, pos=pos, start=P.start, members={g: (short(m['spec']), m['name']) for g, m in P.members.items()}, inst=P.instance)
        print(n, P.level, f(end), S[n]['boss'], {a: len(b) for a, b in c.items()}, len(dead), flush=True)
pickle.dump(S, open(sys.argv[1], 'wb'), -1)
