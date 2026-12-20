"""Damage the Brewmaster takes per hit, by ability and school: ours (telemetry encounter_spell `taken` rows of the named
players in the given encounters) against the reference Brewmaster's DamageTaken events in The Hoardmonger window
(wcl_taken.py). Per hit = (amount + absorbed) / hits: after armor and damage-taken modifiers, before absorbs (Stagger's
share is an absorb on both sides). Abilities both sides took; the school is SpellMisc's SchoolMask (melee: physical).
usage: taken_compare.py REF_TAKEN_JSON TELEMETRY_SQLITE ENCOUNTER[,ENCOUNTER] NAME_PREFIX"""
import json, sqlite3, statistics as st, sys
from collections import defaultdict
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
D = str(ROOT / "data" / "dbc" / "enUS")
SN = wowdb2.open_table("SpellName", directory=D)
SM = wowdb2.open_table("SpellMisc", directory=D)
school = {}
for r in SM.by_id.values():
    if r["DifficultyID"] == 0:
        school[r["SpellID"]] = r["SchoolMask"]
def sname(m):
    return "physical" if m == 1 else "magic" if m else "?"
ref = defaultdict(lambda: [0, 0])
for e in json.loads(Path(sys.argv[1]).read_text())["events"]:
    if e.get("type") != "damage" or e.get("tick"):
        continue
    sid = e["abilityGameID"]
    ref[sid][0] += e["amount"] + e.get("absorbed", 0); ref[sid][1] += 1
db = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True)
encs = [int(x) for x in sys.argv[3].split(",")]
q = (f"SELECT s.spell, SUM(s.amount+s.absorbed), SUM(s.hits) FROM encounter_spell s JOIN encounter_player p ON p.encounter=s.encounter AND p.guid=s.guid "
     f"WHERE s.kind='taken' AND p.name LIKE ? AND s.encounter IN ({','.join('?'*len(encs))}) GROUP BY s.spell")
ours = {(1 if r[0] == 0 else r[0]): (r[1], r[2]) for r in db.execute(q, (sys.argv[4] + "%", *encs))}
print(f"{'ability':28s} {'id':>8s} {'school':8s} | {'ref hits':>8s} {'ref/hit':>9s} | {'ours hits':>9s} {'ours/hit':>9s} | ratio")
by_school = defaultdict(list)
for sid in sorted(set(ref) & set(ours), key=lambda s: -ref[s][0]):
    if sid == 124255:
        continue
    rs, rn = ref[sid]; os_, on = ours[sid]
    if not on or not rn:
        continue
    sc = sname(1 if sid == 1 else school.get(sid, 0))
    ratio = (os_ / on) / (rs / rn)
    by_school[sc].append((ratio, on))
    n = SN.by_id.get(sid)
    print(f"{(n['Name'] if n else 'Melee')[:28]:28s} {sid:8d} {sc:8s} | {rn:8d} {rs/rn:9,.0f} | {on:9d} {os_/on:9,.0f} | {ratio:5.2f}")
for sc, v in by_school.items():
    w = sum(n for _, n in v)
    print(f"{sc:8s} hit-weighted ratio {sum(r*n for r, n in v)/w:.2f} over {len(v)} abilities, median {st.median(r for r, _ in v):.2f}")
