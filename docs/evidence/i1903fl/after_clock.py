"""The seconds from The Hoardmonger's death to the last boss's death, ours and the references' on one definition (i1903ex's clock.py).

usage: uv run --no-project --with 'click>=8.5,<9' python3 after_clock.py ref RUN_ID [RUN_ID...]
       uv run --no-project --with 'click>=8.5,<9' python3 after_clock.py ours DB RUN [--level N]
       ... after_clock.py health RUN_ID        the damage one creature of each entry took, M

A creature fights from the first damage it deals to or takes from the party to its last; summons and creatures that took under FLOOR of the
part's damage are left out. A part ends where the next one's first creature is hit, so the walk to a pull is in the part before it.
nobody: seconds without a creature fighting. alive: seconds by the number of creatures fighting / the party's damage a second then, M."""
import collections, importlib.machinery, importlib.util, json, os, sqlite3, statistics as st, sys
BINS = [(1, 1), (2, 2), (3, 4), (5, 7), (8, 99)]
SUMMONS = {245567, 246591, 244759, 248666, 272074, 244696}
HOARD, SENT, NANEA, NAL = 241812, 244100, 244889, 246404
VALLEY = {241808, 241809, 241813, 241814, 241816}
WINTER = {241869, 241872, 241874, 241876, 241911, 250478}
HEART = {245139, 245143, 245145, 245146, 245148, 245190}
PARTS = ['valley', 'Enduring Winter', 'Sentinel of Winter', 'Heart of Rage', 'Nanea', 'Nalorakk']


def mpc():
    root = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
    L = importlib.machinery.SourceFileLoader("mpc", f"{root}/tools/mplus-compare/mplus-compare")
    m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = m; L.exec_module(m)
    return m


def ref(rid, m, cache=[]):
    r = m.resolve_ref(rid, m.WclCache(m.runtime_root() / "cache" / "warcraftlogs")); actors, _ = r.master()
    gid = lambda a: actors.get(a, {}).get("gameID"); hits = []
    for e in r.events("DamageDone", "Friendlies", 0, None, check=False):
        n = gid(e.get("targetID"))
        if n: hits.append((r.fs(e["timestamp"]), n, (e["targetID"], e.get("targetInstance", 1)), e.get("amount") or 0))
    for e in r.events("DamageTaken", "Friendlies", 0, None, check=False):
        n = gid(e.get("sourceID"))
        if n: hits.append((r.fs(e["timestamp"]), n, (e["sourceID"], e.get("sourceInstance", 1)), 0))
    return f"{rid} +{r.record['mythic_level']}", sorted(hits, key=lambda h: h[0])


def ours(db, run, level):
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); start = {}
    for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone' and payload like '%\"running\"%' order by t", (run,)):
        d = json.loads(p); start.setdefault((d['group'], d['instance_id']), (t - (d.get('elapsed_ms') or 0), d['level'], d.get('holder', '')[-2:]))
    for (group, inst), (t0, lvl, sfx) in start.items():
        if level and lvl != level: continue
        if not c.execute("select 1 from encounter where run_id=? and instance_id=? and encounter_id=3208", (run, inst)).fetchone(): continue
        mem = [g for g, in c.execute("select distinct guid from event where run_id=? and subsystem='Group' and feature='run' and type='enter' and json_extract(payload,'$.group')=?", (run, group))]
        q = ','.join(map(str, mem)); hits = []
        end = c.execute("select max(ended_ms) from encounter where run_id=? and instance_id=? and encounter_id in (3208,3209)", (run, inst)).fetchone()[0]
        for ty, who in (('done', 'target'), ('taken', 'source')):
            for t, e, k, a in c.execute(f"select t, json_extract(payload,'$.{who}_entry'), json_extract(payload,'$.{who}_guid'), json_extract(payload,'$.amount') from event where run_id=? and guid in ({q}) "
                                        f"and subsystem='Combat' and feature='damage' and type=? and t between ? and ?", (run, ty, t0, end)):
                if e: hits.append(((t - t0) / 1000, e, k, (a or 0) if ty == 'done' else 0))
        yield f"{sfx} +{lvl}", sorted(hits, key=lambda h: h[0])


def cut(hits):
    """The parts' bounds, seconds: The Hoardmonger's last hit, then the first hit on each part's creatures after it."""
    at = [max(t for t, e, _, a in hits if e == HOARD and a)]
    first = lambda s, lo: next((t for t, e, _, a in hits if e in s and t > lo), None)
    for s in (WINTER, {SENT}):
        at.append(first(s, at[-1]))
    at.append(max(t for t, e, _, a in hits if e == SENT and a))
    at.append(first({NANEA}, at[-1])); at.append(first({NAL}, at[-1] or at[-2]))
    nal = [t for t, e, _, a in hits if e == NAL and a]
    return at + [max(nal) if nal else None]


def parts(hits):
    b = cut(hits); F = collections.defaultdict(lambda: [9e9, 0, 0.0, 0])
    squall = min((t for t, e, _, a in hits if e == 250478 and a and t > b[0]), default=0)   # the Harsh Winds hit under its entry before it fights
    for t, e, k, a in hits:
        if e in SUMMONS or t < b[0] or (e == 250478 and t < squall): continue
        x = F[k]; x[0] = min(x[0], t); x[1] = max(x[1], t); x[2] += a; x[3] = e
    top = max((x[2] for x in F.values()), default=0)
    F = {k: x for k, x in F.items() if x[2] >= .002 * top and x[3] in VALLEY | WINTER | HEART | {SENT, NANEA, NAL}}
    dps = collections.Counter()
    for t, e, k, a in hits:
        if k in F: dps[int(t)] += a
    out = []
    for i, name in enumerate(PARTS):
        lo, hi = b[i], b[i + 1]
        if lo is None or hi is None: out.append((name, None)); continue
        al = {s: sum(1 for x in F.values() if x[0] < s + 1 and x[1] >= s) for s in range(int(lo), int(hi))}
        row = dict(s=hi - lo, idle=sum(1 for v in al.values() if not v), low=sum(1 for v in al.values() if 0 < v <= 2), alive=[])
        for lo_, hi_ in BINS:
            S = [s for s, v in al.items() if lo_ <= v <= hi_]; row['alive'].append((len(S), sum(dps[s] for s in S) / max(1, len(S)) / 1e6))
        row['dmg'] = sum(v for s, v in dps.items() if lo <= s < hi) / 1e6; row['at'] = lo
        out.append((name, row))
    return b, out


if __name__ == '__main__':
    a = sys.argv[1:]; m = mpc()
    if a[0] == 'health':
        _, hits = ref(a[1], m); T = collections.defaultdict(float); N = {}
        for t, e, k, d in hits: T[(e, k)] += d
        by = collections.defaultdict(list)
        for (e, k), d in T.items(): by[e].append(d / 1e6)
        for e, l in sorted(by.items()): print(e, len(l), 'median M', round(st.median(l), 2), 'max', round(max(l), 2))
        sys.exit()
    src = [ref(x, m) for x in a[1:]] if a[0] == 'ref' else ours(a[1], int(a[2]), int(a[a.index('--level') + 1]) if '--level' in a else 0)
    A = collections.defaultdict(list)
    print('| run | part | begins s | s | nobody fights | fight | 1 alive s / M a s | 2 | 3-4 | 5-7 | 8+ | damage M |\n' + '|---' * 12 + '|')
    for name, hits in src:
        b, P = parts(hits)
        for part, r in P:
            if not r: print(f'| {name} | {part} | not reached |' + ' |' * 9); continue
            A[part].append(r)
            print(f"| {name} | {part} | {r['at']:.0f} | {r['s']:.0f} | {r['idle']} | {r['s'] - r['idle']:.0f} | " + ' | '.join(f'{s} / {d:.2f}' if s else '0' for s, d in r['alive']) + f" | {r['dmg']:.0f} |")
        got = [r for _, r in P if r]; print(f"| {name} | **all** | {b[0]:.0f} | {sum(r['s'] for r in got):.0f} | {sum(r['idle'] for r in got)} | {sum(r['s'] - r['idle'] for r in got):.0f} | " + ' | '.join(str(sum(r['alive'][i][0] for r in got)) for i in range(5)) + f" | {sum(r['dmg'] for r in got):.0f} |")
    for part in PARTS:
        R = A[part]
        if R: print(f"| median | {part} | | {st.median(r['s'] for r in R):.0f} | {st.median(r['idle'] for r in R):.0f} | {st.median(r['s'] - r['idle'] for r in R):.0f} | " + ' | '.join(f"{st.median(r['alive'][i][0] for r in R):.0f}" for i in range(5)) + f" | {st.median(r['dmg'] for r in R):.0f} |")
