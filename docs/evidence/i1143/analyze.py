"""Item 1143 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> [window_seconds=620].
All-bot Stormwind Stockade parties (finder dungeon 12, map 34): a Brewmaster Monk tank (Ybmt*), a Restoration Shaman
healer (Yrsh*), three Arcane Mages (Ymag*). Rows read (Bot.Debug.SpellHits / Bot.Debug.CombatMetrics):
  Combat.rotation.cast_verified / cast_refused  - the mages' casts and refusals
  Combat.metrics.arcane_read                   - per Arcane Blast 30451 / Arcane Barrage 44425 hit: Arcane Charges (power 16)
                                                 and Arcane Charge 36032 stacks at the cast, the hit's damage, primary flag
  Combat.metrics.clearcasting_roll             - per qualifying cast: the Clearcasting 79684 roll (chance, procced)
  Combat.metrics.spellhit                      - per hit: spell, victim, amount, sp
  Combat.metrics.bot                           - the run's own per-member totals (written at the run's end)
Window: each party's first map 34 entry + window_seconds."""
import sqlite3, json, sys, collections, statistics

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); RUN = int(sys.argv[2])
WIN = int(sys.argv[3]) * 1000 if len(sys.argv) > 3 else 620000
BLAST, BARRAGE, MISSILES, WAVE, EXPLOSION, CC_BUFF = 30451, 44425, 5143, 7268, 1449, 263725
NAMES = {30451: 'Arcane Blast', 44425: 'Arcane Barrage', 5143: 'Arcane Missiles', 1449: 'Arcane Explosion',
         1459: 'Arcane Intellect', 2139: 'Counterspell', 190336: 'Conjure Refreshment', 45438: 'Ice Block', 122: 'Frost Nova'}
COEF = {BLAST: 1.4869999885559082, BARRAGE: 0.8795199990272522}
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e left join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
P = lambda r: json.loads(r[4])

first_enter = {}; members = collections.defaultdict(set); inst = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and r[5] == 34 and P(r).get('group'):
        g = P(r)['group']; first_enter.setdefault(g, r[0])
        if P(r).get('instance_id'): inst.setdefault(g, P(r)['instance_id'])
        if P(r).get('what') == 'member' and r[1]: members[g].add(r[1])
groups = sorted(first_enter)
win_of = {}
for g in groups:
    for m in members[g]: win_of[m] = (first_enter[g], first_enter[g] + WIN)
mages = sorted(m for g in groups for m in members[g] if m.startswith('Ymag'))
inwin = lambda r: r[1] in win_of and win_of[r[1]][0] <= r[0] <= win_of[r[1]][1]

print('== parties (group, instance, members, first map 34 entry t)')
for g in groups:
    print(f'  {g} instance {inst.get(g)} {sorted(members[g])} {first_enter[g]}')

casts = collections.defaultdict(collections.Counter); refused = collections.defaultdict(collections.Counter)
cv = collections.defaultdict(list)          # mage -> [(t, spell, power_before)]
reads = collections.defaultdict(list)       # mage -> [(t, spell, charges, stacks, damage, primary)]
rolls = collections.defaultdict(list)       # mage -> [(t, spell, procced, buff_up)]
hits = collections.defaultdict(list)        # mage -> [(t, spell, victim, amount, sp)]
maxmana = collections.Counter()
for r in rows:
    if r[1] not in mages or not inwin(r): continue
    p = P(r)
    if r[3] == 'cast_verified':
        casts[r[1]][p['spell']] += 1; cv[r[1]].append((r[0], p['spell'], p.get('power_before')))
        if p.get('power_before') is not None: maxmana[r[1]] = max(maxmana[r[1]], p['power_before'])
    elif r[3] == 'cast_refused':
        refused[r[1]][(p.get('spell'), p.get('result') or p.get('reason') or p.get('why'))] += 1
    elif r[3] == 'arcane_read':
        reads[r[1]].append((r[0], p['spell'], p['charges'], p['stacks'], p['damage'], p['primary']))
    elif r[3] == 'clearcasting_roll':
        rolls[r[1]].append((r[0], p['spell'], p['procced'], p['buff_up']))
    elif r[3] == 'spellhit' and p.get('caster') == r[1]:
        hits[r[1]].append((r[0], p['spell'], p['victim'], p['amount'], p['sp']))

print(f'\n== (1) casts per mage (cast_verified, window {WIN // 1000} s): Arcane Blast share')
pool = collections.Counter()
for m in mages:
    c = casts[m]; tot = sum(c.values()); pool.update(c)
    print(f'  {m}: total {tot}, Blast {c[BLAST]} ({100 * c[BLAST] / max(tot, 1):.0f}%), Barrage {c[BARRAGE]}, Missiles {c[MISSILES]}, '
          f'Explosion {c[EXPLOSION]}, other {dict((NAMES.get(k, k), v) for k, v in c.items() if k not in (BLAST, BARRAGE, MISSILES, EXPLOSION))}')
tot = sum(pool.values())
print(f'  pooled: total {tot}, ' + ', '.join(f'{NAMES.get(k, k)} {v} ({100 * v / tot:.0f}%)' for k, v in pool.most_common()))

print('\n== (2) Arcane Barrage casts by Arcane Charges at the cast (arcane_read, primary hit) and why a Barrage was below 4')
bc = collections.Counter(); below = collections.Counter(); mismatch = 0; nread = 0
for m in mages:
    mc = collections.Counter()
    for (t, sp, ch, st, dmg, prim) in reads[m]:
        nread += 1
        if ch != st: mismatch += 1
        if sp != BARRAGE or not prim: continue
        mc[ch] += 1; bc[ch] += 1
        if ch < 4:
            # the bot's own cast_verified row of that Barrage (the verifier reads after the hit): mana before the cast
            prev = [x for x in cv[m] if x[1] == BARRAGE and t - 1000 <= x[0] <= t + 4000]
            pb = prev[0][2] if prev else None
            pct = 100 * pb / maxmana[m] if pb is not None and maxmana[m] else None
            below['mana<15%' if pct is not None and pct < 15 else ('no cast row' if pct is None else 'fallback (mana >= 15%)')] += 1
    print(f'  {m}: ' + ', '.join(f'{k} charges {v}' for k, v in sorted(mc.items())))
print(f'  pooled: ' + ', '.join(f'{k} charges {v}' for k, v in sorted(bc.items())) +
      f'; at 4: {100 * bc[4] / max(sum(bc.values()), 1):.1f}%; below 4 by reason {dict(below)}')
print(f'  Arcane Charges (power 16) vs Arcane Charge 36032 stacks at the cast: {mismatch} of {nread} reads differ')

print('\n== (3) damage by Arcane Charges at the cast (arcane_read primary hits; damage before the victim\'s modifiers)')
spm = {m: statistics.median([h[4] for h in hits[m]]) if hits[m] else None for m in mages}
for sp_id in (BLAST, BARRAGE):
    byc = collections.defaultdict(list)
    for m in mages:
        for (t, s, ch, st, dmg, prim) in reads[m]:
            if s == sp_id and prim and spm[m]: byc[ch].append((dmg, dmg / (COEF[sp_id] * spm[m])))
    base = statistics.mean(x[1] for x in byc[0]) if byc.get(0) else None
    print(f'  {NAMES[sp_id]} (coefficient {COEF[sp_id]:.4f}):')
    for ch in sorted(byc):
        d = [x[0] for x in byc[ch]]; k = statistics.mean(x[1] for x in byc[ch])
        print(f'    {ch} charges: hits {len(d)}, mean {statistics.mean(d):.0f}, median {statistics.median(d):.0f}, '
              f'damage / (coefficient x sp) {k:.2f}' + (f', vs 0 charges {k / base:.2f}x' if base else ''))
blast0 = [d / (COEF[BLAST] * spm[m]) for m in mages for (t, s, ch, st, d, pr) in reads[m] if s == BLAST and ch == 0 and pr and spm[m]]
if blast0:
    spec = statistics.mean(blast0)
    print(f'  spec multiplier from 0-charge Arcane Blast: {spec:.3f} (damage / (1.487 x sp)); Arcane Barrage per charge count '
          f'relative to its own 0-charge hit (0.8795 x sp x that multiplier):')
    for ch in range(5):
        v = [d / (COEF[BARRAGE] * spm[m] * spec) for m in mages for (t, s, c, st, d, pr) in reads[m] if s == BARRAGE and c == ch and pr and spm[m]]
        if v: print(f'    {ch} charges: {statistics.mean(v):.2f}x (expected {1 + 0.9 * ch:.1f}x), hits {len(v)}')
    for ch in range(5):
        v = [d / (COEF[BLAST] * spm[m] * spec) for m in mages for (t, s, c, st, d, pr) in reads[m] if s == BLAST and c == ch and pr and spm[m]]
        if v: print(f'    Arcane Blast {ch} charges: {statistics.mean(v):.2f}x (expected {1 + 0.6 * ch:.1f}x), hits {len(v)}')
print('  sp (median of each mage\'s spellhit rows): ' + ', '.join(f'{m} {spm[m]}' for m in mages))

print('\n== (4) Clearcasting 79684 rolls, Clearcasting 263725, Arcane Missiles')
rc = collections.defaultdict(lambda: [0, 0]); waves = []; splash = 0; multi = 0; wave_hits = 0; chan = 0
for m in mages:
    for (t, s, pr, up) in rolls[m]:
        rc[s][0] += 1; rc[s][1] += pr
    starts = [x[0] for x in rolls[m] if x[1] == MISSILES]
    w = [h for h in hits[m] if h[1] == WAVE]; wave_hits += len(w)
    for i, t0 in enumerate(starts):
        t1 = min(t0 + 3200, starts[i + 1] if i + 1 < len(starts) else t0 + 3200)
        ch = [h for h in w if t0 <= h[0] < t1]; chan += 1
        waves.append(len(ch))
        if len({h[2] for h in ch}) > 1: multi += 1
        by_t = collections.Counter(h[0] for h in ch)
        splash += sum(v - 1 for v in by_t.values() if v > 1)
allr = sum(v[0] for v in rc.values()); allp = sum(v[1] for v in rc.values())
print('  rolls by spell: ' + ', '.join(f'{NAMES.get(s, s)} {v[1]}/{v[0]} ({100 * v[1] / v[0]:.1f}%)' for s, v in sorted(rc.items())) +
      f'; all {allp}/{allr} ({100 * allp / max(allr, 1):.1f}%)')
print(f'  Arcane Missiles 5143 cast_verified {pool[MISSILES]}; channels (5143 rolls) {chan}; 7268 hits {wave_hits}; '
      f'waves per channel {dict(sorted(collections.Counter(waves).items()))}, median {statistics.median(waves) if waves else "-"}')
print(f'  7268 extra hits at the same instant (splash on a second target) {splash}; channels whose waves hit more than one victim {multi}')
# Clearcasting 263725 consumption: each Arcane Missiles cast needs the buff (CasterAuraSpell) and spends its one charge,
# so between two Missiles casts of a mage there is at least one proc (a roll that procced, the Missiles' own included).
unbacked = 0; procs_m = 0
for m in mages:
    seq = sorted(rolls[m]); have = 0
    for (t, s, pr, up) in seq:
        if s == MISSILES:
            if have == 0: unbacked += 1
            have = 0
        if pr: have += 1; procs_m += 1
print(f'  Clearcasting consumption: {procs_m} procs, {chan} Missiles casts, Missiles casts with no proc since the previous '
      f'Missiles cast {unbacked} (0 = each cast spent its buff)')
ref = collections.Counter()
for m in mages: ref.update({(int(k[0]) if str(k[0]).isdigit() else k[0], k[1]): v for k, v in refused[m].items()})
print('  mage cast_refused (spell, result): ' + ', '.join(f'{NAMES.get(k[0], k[0])} {k[1]} {v}' for k, v in ref.most_common()))

print('\n== (5) per-mage damage: spellhit sum in the window, and the run\'s own combatmetrics bot row (dealt, whole run)')
mbot = {}
for r in rows:
    if r[2] == 'metrics' and r[3] == 'bot':
        p = P(r); mbot.setdefault(p['name'], (p, r[0]))
runs = {P(r)['group']: P(r) for r in rows if r[2] == 'metrics' and r[3] == 'run' and P(r).get('map') == 34}
dealt_all = []
for g in groups:
    rr = runs.get(g, {})
    print(f'  {g}: run seconds {rr.get("seconds")}, pulls {rr.get("pulls")}, kills {rr.get("kills")}, deaths {rr.get("deaths")}, why {rr.get("why")!r}')
    for m in sorted(members[g]):
        if not m.startswith('Ymag'): continue
        s = sum(h[3] for h in hits[m]); mb = mbot.get(m, ({}, 0))[0]
        dealt_all.append(mb.get('dealt'))
        print(f'    {m}: spellhit sum {s}, combatmetrics dealt {mb.get("dealt")} ({mb.get("dealt_hits")} hits), deaths {mb.get("deaths")}')
d = [x for x in dealt_all if x is not None]
if d: print(f'  pooled combatmetrics dealt per Arcane Mage: median {statistics.median(d):.0f}, worst {min(d)}, best {max(d)} (n {len(d)})')
