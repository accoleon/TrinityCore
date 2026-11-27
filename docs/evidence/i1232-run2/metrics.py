"""Item 1232 run 2 numbers over a bots-events window: metrics.py <window.sqlite> <creatures.tsv> <groups,comma>.
creatures.tsv: the world creature rows of map 33 (guid id x y z MovementType wander_distance leaderGUID leaderMovementType PathId).
Per party and pooled: link=none adds by kind (patrol / wander / still, as adds.py: the spawn's or its formation leader's
MovementType); the planned head joining a patrol_first swap (pull.add spawn_id == patrol_first head_spawn, same group and
pull_n); link=none adds in pulls whose picker is engaged; pull.patrol_first, pull.patrol_first_refused (by why),
pull.patrol_wait by result with the median / max wait_ms of the ended waits; wanderers planned in (in_pack) and how
many of them then fought (a pull.kill row with in_pack true, or any damage row naming the spawn)."""
import sqlite3, sys, json, collections, statistics
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
sp = {}
for i, line in enumerate(open(sys.argv[2])):
    if i == 0: continue
    f = line.rstrip('\n').split('\t')
    sp[int(f[0])] = dict(mt=int(f[5]), lmt=int(f[8]))
G = sys.argv[3].split(',')
def kind(s):
    s = sp.get(s)
    if not s: return 'no_row'
    return 'patrol' if (s['mt'] == 2 or s['lmt'] == 2) else ('wander' if s['mt'] == 1 else 'still')
P = lambda r: json.loads(r)
pooled = collections.Counter(); waits = []
for g in G:
    rows = lambda typ: [(i, P(p)) for i, p in c.execute("select id,payload from event where feature='pull' and type=? and json_extract(payload,'$.group')=? order by t", (typ, g))]
    pulls = {p['pull_n']: p for _, p in rows('pull') if p.get('result') == 'pulling'}
    adds = [p for _, p in rows('add') if p.get('link') == 'none']
    pf = rows('patrol_first'); pfr = rows('patrol_first_refused'); pw = rows('patrol_wait')
    k = collections.Counter(kind(a['spawn_id']) for a in adds)
    swaps = {(p['pull_n'], p['head_spawn']) for _, p in pf}
    head_join = sum(1 for a in adds if (a['pull_n'], a['spawn_id']) in swaps)
    eng = [a for a in adds if pulls.get(a['pull_n'], {}).get('picker') == 'engaged']
    engk = collections.Counter(kind(a['spawn_id']) for a in eng)
    res = collections.Counter(p['result'] for _, p in pw)
    w = [p['wait_ms'] for _, p in pw if p['result'] in ('away', 'gave_up', 'first', 'gone', 'switched') and p.get('wait_ms', 0) > 0]
    waits += w
    inpack = {p['spawn_id'] for _, p in pw if p['result'] == 'in_pack'}
    fought = sum(1 for s in inpack if c.execute("select 1 from event where feature='pull' and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.spawn_id')=? limit 1", (g, s)).fetchone())
    print(f"== {g}")
    print(f"  link=none adds {len(adds)} by kind {dict(k)}; patrol+wander {k['patrol'] + k['wander']}")
    print(f"  planned head joins a patrol_first swap: {head_join} (swaps {len(pf)})")
    print(f"  link=none adds in engaged pulls: {len(eng)} {dict(engk)}")
    print(f"  patrol_first {len(pf)}; patrol_first_refused {len(pfr)} {dict(collections.Counter(p['why'] for _, p in pfr))}")
    print(f"  patrol_wait {dict(res)}; ended waits with wait_ms>0: n {len(w)} median {statistics.median(w) if w else None} max {max(w) if w else None}")
    print(f"  wanderers planned in (in_pack) {len(inpack)}, killed by the party in this run {fought}")
    for key, v in (('adds', len(adds)), ('patrol', k['patrol']), ('wander', k['wander']), ('still', k['still']), ('head_join', head_join),
                   ('engaged_adds', len(eng)), ('patrol_first', len(pf)), ('refused', len(pfr)), ('in_pack', len(inpack))):
        pooled[key] += v
    for r, n in res.items(): pooled['wait_' + r] += n
print("== pooled", dict(pooled))
print("   patrol+wander link=none adds", pooled['patrol'] + pooled['wander'],
      "; waits ended with wait_ms>0: n", len(waits), "median", statistics.median(waits) if waits else None, "max", max(waits) if waits else None)
