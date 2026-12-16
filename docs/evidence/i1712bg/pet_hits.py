"""Unholy summon spells per wave: the pre-critical amount per hit from the spells.dmgcalc lines of a Server.log (median, outside
and inside the 12.1 Class Set 4pc execute window), and from telemetry the hits, critical %, mean per hit, k/s and the mean critical
hit (total minus the non-critical hits at the dmgcalc mean, over the critical hits).
usage: python3 pet_hits.py SERVER_LOG DB E1,E2,E3"""
import re, sqlite3, statistics, sys, collections
log, db, encs = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split(',')]
PETS = {(264321, 1297086): 'Lord Necrotic Bolt', (163366, 1297055): 'Magus Necrotic Bolt', (163366, 1297091): 'Magus Withering Grasp',
        (149555, 1244347): 'Abomination Disease Cloud', (217228, 434574): 'Blood Beast Corrupted Blood',
        (237409, 199373): 'Lesser Ghoul Claw', (237409, 1294264): 'Lesser Ghoul Death Order', (26125, 91776): 'Risen Ghoul Claw',
        (26125, 91778): 'Risen Ghoul Sweeping Claws'}
pre = collections.defaultdict(list)
rx = re.compile(r'DmgDone caster (\d+) owner Liagletox\w* spell (\d+) .* pctDone ([\d.]+) pre \d+ post (\d+)')
for line in open(log, errors='replace'):
    m = rx.search(line)
    if m and (int(m[1]), int(m[2])) in PETS:
        pre[(int(m[1]), int(m[2]))].append((float(m[3]), int(m[4])))
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
dur = sum(c.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0] for e in encs)
print(f"{'spell':28} {'pre-crit med':>12} {'(execute)':>9} {'hits/pull':>9} {'crit%':>6} {'per hit':>8} {'crit hit':>8} {'k/s':>6}")
for key, name in PETS.items():
    amount = hits = crits = 0
    for e in encs:
        r = c.execute("select sum(s.amount), sum(s.hits), sum(s.crits) from encounter_spell s join encounter_player p on p.encounter=s.encounter "
                      "and p.guid=s.guid where s.encounter=? and p.spec=252 and s.kind='damage' and s.source_entry=? and s.spell=?", (e, *key)).fetchone()
        amount += r[0] or 0; hits += r[1] or 0; crits += r[2] or 0
    v = pre.get(key, [])
    normal = [p for d, p in v if d < 3.6 or key[1] not in (1297086, 1297055)]
    execute = [p for d, p in v if d >= 3.6 and key[1] in (1297086, 1297055)]
    mean_pre = statistics.mean(p for _, p in v) if v else 0
    crit_hit = (amount - mean_pre * (hits - crits)) / crits if crits else 0
    print(f"{name:28} {statistics.median(normal) if normal else 0:12.0f} {statistics.median(execute) if execute else 0:9.0f} {hits/len(encs):9.0f} "
          f"{100*crits/hits if hits else 0:5.0f}% {amount/hits if hits else 0:8.0f} {crit_hit:8.0f} {amount/dur/1000:6.1f}")
