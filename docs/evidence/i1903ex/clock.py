"""The seconds from the key start to The Hoardmonger's pull, ours and the reference's on one definition.

usage: clock.py ours DB RUN [--party SFX] [--gaps]
       uv run --no-project --with click python3 clock.py ref RUN_ID [RUN_ID...] [--gaps]

A creature fights from the first damage it deals to or takes from the party to its last. Summons, critters and creatures that took under
0.5M are left out. The window ends at The Hoardmonger's first damage (ours: its engage), else at the gate's failure or the last damage.
A stand is a run of seconds with one creature or more fighting, gaps under 2 s joined. alive: the seconds by the number of creatures fighting.
overlap: the mean number of creatures fighting over the fighting seconds. joins: the creatures first hit while three seconds or
more older ones still fight."""
import bisect, collections, importlib.machinery, importlib.util, json, math, os, sqlite3, statistics, sys
BOSS = 241812
SUMMONS = {245567, 246591, 244759, 248666, 272074}
FLOOR = 0.5e6
BINS = [(1, 1), (2, 2), (3, 4), (5, 7), (8, 99)]


def ours(db, run, only=None):
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    keys = {}
    for name, t, g in c.execute("select b.name, min(e.t), json_extract(e.payload,'$.group') from event e join bot b using(guid) where e.run_id=? and feature='run' and "
                             "type='keystone' and json_extract(payload,'$.result')='running' and json_extract(payload,'$.level')=24 group by b.name", (run,)):
        keys[name[-2:]] = min(t, keys.get(name[-2:], t))
    for sfx in sorted(keys):
        if only and sfx != only: continue
        t0 = keys[sfx]
        mem = dict(c.execute("select guid, name from bot where name like ?", ('%' + sfx,)))
        q = ','.join(map(str, mem))
        end, why = None, 'log end'
        for t, f, ty, p in c.execute(f"select t, feature, type, payload from event where run_id=? and guid in ({q}) and t>=? and subsystem='Group' and "
                                     "((feature='gate' and type='failed') or (feature='pull' and type='engaged')) order by t", (run, t0)):
            if ty == 'failed': end, why = (t - t0) / 1000, 'gate failed'; break
            if json.loads(p).get('entry') == BOSS: end, why = (t - t0) / 1000, 'boss'; break
        F = {}; dps = collections.Counter(); last = 0
        for t, k, e, a in c.execute(f"select t, json_extract(payload,'$.target_guid'), json_extract(payload,'$.target_entry'), json_extract(payload,'$.amount') from event "
                                    f"where run_id=? and guid in ({q}) and subsystem='Combat' and feature='damage' and type='done' and t>=? order by t", (run, t0)):
            s = (t - t0) / 1000
            if end and s > end: break
            if not k or not k.startswith('Creature') or e in SUMMONS: continue
            x = F.setdefault(k, [s, s, 0.0, e]); x[1] = s; x[2] += a or 0; dps[int(s)] += a or 0; last = s
        for t, k, e in c.execute(f"select t, json_extract(payload,'$.source_guid'), json_extract(payload,'$.source_entry') from event where run_id=? and guid in ({q}) "
                                 "and subsystem='Combat' and feature='damage' and type='taken' and t>=? order by t", (run, t0)):
            s = (t - t0) / 1000
            if k in F and (not end or s <= end): F[k][0] = min(F[k][0], s); F[k][1] = max(F[k][1], s)
        yield sfx, end or last, why, F, dps


def ref(ids):
    root = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
    L = importlib.machinery.SourceFileLoader("mpc", f"{root}/tools/mplus-compare/mplus-compare")
    mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
    C = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
    for rid in ids:
        r = mpc.resolve_ref(rid, C); actors, _ = r.master(); pl = r.players()
        end = next(p["fight_start_s"] for p in r.record["pulls"] if p["boss"] == "The Hoardmonger")
        F = {}; dps = collections.Counter()
        gid = lambda i: actors.get(i, {}).get("gameID")
        for v in mpc.ref_player_damage(r, 0, end).values():
            for d in v:
                e = gid(int(d[5].split('.')[0]))
                if e in SUMMONS or e == BOSS or d[0] > end: continue
                x = F.setdefault(d[5], [d[0], d[0], 0.0, e]); x[0] = min(x[0], d[0]); x[1] = max(x[1], d[0]); x[2] += d[2]; dps[int(d[0])] += d[2]
        for e in r.events("DamageTaken", "Friendlies", 0, end, check=False):
            k = f'{e.get("sourceID")}.{e.get("sourceInstance", 0)}'; t = r.fs(e["timestamp"])
            if k in F and t <= end: F[k][0] = min(F[k][0], t); F[k][1] = max(F[k][1], t)
        yield f"{rid} +{r.record['mythic_level']}", end, 'boss', F, dps


def table(name, end, why, F, dps, gaps):
    F = {k: v for k, v in F.items() if v[2] >= FLOOR and v[3] != BOSS}
    n = int(end); alive = [0] * (n + 1)
    for a, z, _, _ in F.values():
        for b in range(int(a), min(n, int(z)) + 1): alive[b] += 1
    fight = [x > 0 for x in alive[:n]]; stands = []; b = 0
    while b < n:
        if not fight[b]: b += 1; continue
        e = b
        while e < n and (fight[e] or any(fight[e:e + 2])): e += 1
        stands.append((b, e)); b = e
    fs = sum(fight); hp = sum(v[2] for v in F.values())
    by = [sum(1 for x in alive[:n] if lo <= x <= hi) for lo, hi in BINS]
    dm = [sum(dps[i] for i in range(n) if lo <= alive[i] <= hi) / max(1, s) / 1e6 for (lo, hi), s in zip(BINS, by)]
    joins = sum(1 for k, v in F.items() if any(o[0] <= v[0] - 3 and o[1] >= v[0] + 3 for q, o in F.items() if q != k))
    row = [name, why, round(end), len(F), f'{hp / 1e6:.0f}', len(stands), n - fs, fs, f'{sum(alive[:n]) / max(1, fs):.1f}', f'{hp / max(1, fs) / 1e6:.2f}', joins] + \
          [f'{s} / {d:.2f}' if s else '0' for s, d in zip(by, dm)]
    print('| ' + ' | '.join(map(str, row)) + ' |')
    if gaps:
        for a, z in stands:
            new = sorted((round(v[0]), round(v[1]), v[3]) for v in F.values() if a <= v[0] < z)
            print(f'    stand {a}-{z}: ' + ' '.join(f'{e}@{x}-{y}' for x, y, e in new))
    return dict(end=end, n=len(F), hp=hp, stands=len(stands), idle=n - fs, fs=fs, by=by, dm=dm, joins=joins, F=F, alive=alive, dps=dps)


if __name__ == '__main__':
    a = sys.argv[1:]; gaps = '--gaps' in a; only = a[a.index('--party') + 1] if '--party' in a else None
    print('| party | ends | s | creatures | damage M | stands | nobody fights s | fight s | mean alive | dps M | joins | 1 alive s / dps | 2 | 3-4 | 5-7 | 8+ |')
    print('|---' * 16 + '|')
    src = ours(a[1], int(a[2]), only) if a[0] == 'ours' else ref([x for x in a[1:] if x.isdigit()])
    R = [table(*x, gaps) for x in src]
    if len(R) > 1:
        m = lambda f: statistics.mean(f(r) for r in R)
        print(f"| mean | | {m(lambda r: r['end']):.0f} | {m(lambda r: r['n']):.1f} | {m(lambda r: r['hp']) / 1e6:.0f} | {m(lambda r: r['stands']):.1f} | {m(lambda r: r['idle']):.0f} | {m(lambda r: r['fs']):.0f} | | | {m(lambda r: r['joins']):.1f} | "
              + ' | '.join(f"{m(lambda r: r['by'][i]):.0f} / {sum(r['by'][i] * r['dm'][i] for r in R) / max(1, sum(r['by'][i] for r in R)):.2f}" for i in range(len(BINS))) + ' |')
