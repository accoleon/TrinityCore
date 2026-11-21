import json, sys, collections
recs = [json.loads(l) for l in open(sys.argv[1])]
lev = [r for r in recs if r['source'] == 'zygor' and r['guide'].startswith('Leveling Guides')]
def coord_only(r):
    return (r['action'] == 'objective' and (r.get('objective_index') is None or r['objective_index'] < 0)
            and not r.get('npc_id') and not r.get('gameobject_id') and not r.get('item_id')
            and r.get('instance_map') is None and r.get('world_x') is not None and not r.get('in_vehicle')
            and r.get('loc_source') in ('zone', 'manual', 'inherited', 'npc', 'poi') and not r.get('bound'))
arr = lambda r: coord_only(r) and r.get('quest_id')
# routes per (guide, faction): rows of that faction plus Both, in file order
groups = collections.defaultdict(list)
for r in lev:
    groups[(r['guide'], r['faction'])].append(r)
routes = {}
for (g, f), rows in groups.items():
    if f == 'Both':
        continue
    routes[(g, f)] = [r for r in lev if r['guide'] == g and r['faction'] in (f, 'Both')] if False else None
# simpler: dedupe by id(), walk each guide's rows in file order
byguide = collections.defaultdict(list)
for r in lev:
    byguide[r['guide']].append(r)
A = [r for r in lev if arr(r)]
c = collections.Counter()
walk_rows, noway_walk, noway_nowalk, cross_map = [], [], [], []
for g, rows in byguide.items():
    for i, r in enumerate(rows):
        if not arr(r):
            continue
        walk = None
        j = i - 1
        while j >= 0 and rows[j]['order'] == r['order']:
            if coord_only(rows[j]) and not rows[j].get('quest_id') and rows[j]['faction'] in (r['faction'], 'Both'):
                walk = rows[j]; break
            j -= 1
        prev = rows[i - 1] if i else None
        if walk: walk_rows.append((walk, r))
        if r.get('no_walk'):
            (noway_walk if walk else noway_nowalk).append((walk, r))
        if prev and prev.get('map_id') is not None and r.get('map_id') is not None and prev['map_id'] != r['map_id']:
            cross_map.append((prev, r))
print("arrival rows (|q coordinate-only objective, not |invehicle, not bound):", len(A), "over", len({r['guide'] for r in A}), "guides")
print("  with `< N` radius:", sum(1 for r in A if r.get('arrive_radius')), " default 3 yd:", sum(1 for r in A if not r.get('arrive_radius')))
print("  with |c:", sum(1 for r in A if '|c' in r['raw'].replace('|complete','')), " with a |complete condition:", sum(1 for r in A if any(cd.get('role')=='complete' for cd in r.get('conditions') or [])))
print("  |noway:", sum(1 for r in A if r.get('no_walk')), " of which with a walk row before (wait on its point):", len(noway_walk), " without (old hop, advanced):", len(noway_nowalk))
print("quest-less walk rows before an arrival row (now walked while the arrival is open):", len({id(w) for w, _ in walk_rows}))
print("arrival rows whose preceding row is on another map:", len(cross_map))
print("--- noway arrival rows with a walk row (all):")
for w, r in noway_walk:
    print("  %s | step %s | WALK: %s || ARRIVE: %s" % (r['guide'], r['order'], w['raw'][:90], r['raw'][:110]))
print("--- cross-map samples:")
for p, r in cross_map[:8]:
    print("  %s | step %s | prev map %s: %s || map %s: %s" % (r['guide'], r['order'], p['map_id'], p['raw'][:70], r['map_id'], r['raw'][:90]))
print("--- arrival samples across guides:")
seen = set()
for r in A:
    k = r['guide'].split('\\')[1] if '\\' in r['guide'] else r['guide']
    if k in seen: continue
    seen.add(k)
    print("  %s | step %s | %s" % (r['guide'], r['order'], r['raw'][:120]))
    if len(seen) >= 8: break
print("--- noway-without-walk samples:")
for _, r in noway_nowalk[:6]:
    print("  %s | step %s | %s" % (r['guide'], r['order'], r['raw'][:120]))
