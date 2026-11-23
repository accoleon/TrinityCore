"""Item 1144 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id>.
Rows (Bot.Debug.SpellHits):
  Combat.metrics.arcane_read - per Arcane Blast 30451 / Arcane Barrage 44425 hit: Arcane Charges (power 16) and Arcane
                               Charge 36032 stacks at the cast, the hit's damage
  Combat.metrics.arcane_sync - spell_mage_arcane_charge_sync: phase load (power restore in Player::LoadFromDB, before
                               the player is in world), login, map (Map::AddPlayerToMap) and world (a power-16 write
                               that found stacks != charges, before its correction)
Prints: arcane_read totals and mismatches per spell; every arcane_sync correction; for each correction (world/map/load
with stacks != charges) and each login, the mage's next three arcane_read rows."""
import sqlite3, json, sys, collections

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); RUN = int(sys.argv[2])
rows = db.execute("select e.t, b.name, e.type, e.map, e.payload from event e left join bot b using(guid) "
                  "where run_id=? and e.type in ('arcane_read','arcane_sync','logout') order by e.t, e.id", (RUN,)).fetchall()
reads = collections.defaultdict(list)
tot = collections.Counter(); bad = collections.Counter(); damage = collections.defaultdict(list)
for t, n, ty, m, p in rows:
    p = json.loads(p)
    if ty == 'arcane_read':
        reads[n].append((t, p))
        tot[p['spell']] += 1
        if p['charges'] != p['stacks']:
            bad[p['spell']] += 1
            print(f'MISMATCH {t} {n} {p}')
        if p['primary']:
            damage[(p['spell'], p['stacks'])].append(p['damage'])
print(f'== run {RUN}: arcane_read rows')
for sp in sorted(tot):
    print(f'  spell {sp}: {tot[sp]} rows, {bad[sp]} with charges != stacks')
print(f'  total {sum(tot.values())}, mismatched {sum(bad.values())}')
print('== primary-hit damage by stacks at the cast (median, n)')
for (sp, st), v in sorted(damage.items()):
    v = sorted(v); print(f'  spell {sp} stacks {st}: median {v[len(v) // 2]} n {len(v)}')
print('== arcane_sync corrections / login rows, each with the next three arcane_read rows of that mage')
for t, n, ty, m, p in rows:
    if ty == 'logout':
        print(f'{t} {n} logout map {m} {p}'); continue
    if ty != 'arcane_sync':
        continue
    q = json.loads(p)
    if q['phase'] == 'login' or q['charges'] != q['stacks']:
        print(f'{t} {n} arcane_sync map {m} {p}')
        for rt, rp in [r for r in reads[n] if r[0] > t][:3]:
            print(f'    +{(rt - t) / 1000:.1f}s arcane_read {rp}')
