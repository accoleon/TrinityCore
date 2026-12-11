"""Frost death knight on-GCD casts per minute per Nek'zali pull against the reference kill's Frost death knight, beside the
encounter report's active % (GCD-covered time). args: events.sqlite reference.json [encounter row id ...]"""
import json, sqlite3, sys

ON_GCD = [49020, 49143, 49184, 439843, 45524, 279302, 207230, 1249658, 196770, 49998]
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
ref = json.load(open(sys.argv[2]))
p = [p for p in ref['players'] if p['spec'] == 'DeathKnight-Frost'][0]
n = sum(p['cast_counts'].get(str(s), {}).get('n', 0) for s in ON_GCD)
print(f"reference {ref['report']}#{ref['fight']}: Frost death knight {n} on-GCD casts in {ref['duration_s']:.1f} s = {n / ref['duration_s'] * 60:.1f}/min "
      f"(Warcraft Logs active {float(p['active_s']) / ref['duration_s'] * 100:.0f}%, which counts auto attacks)")
ids = [int(a) for a in sys.argv[3:]] or [r[0] for r in db.execute("select id from encounter where encounter_id=3470 order by id")]
for eid in ids:
    dur = db.execute("select (ended_ms - opened_ms) / 1000.0 from encounter where id=?", (eid,)).fetchone()[0]
    for name, casts, act, pres in db.execute(
            "select p.name, sum(s.hits), p.active_ms, p.present_ms from encounter_spell s join encounter_player p on p.encounter=s.encounter and p.guid=s.guid "
            f"where s.encounter=? and p.spec=251 and s.kind='cast' and s.spell in ({','.join(map(str, ON_GCD))}) group by p.name", (eid,)):
        print(f"encounter {eid}: {name} {casts} on-GCD casts in {dur:.1f} s = {casts / dur * 60:.1f}/min, active {100.0 * act / pres:.1f}%")
