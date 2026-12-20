"""Pre-armor damage of a normal (non-critical) hit per ability: ours from the spells.dmgcalc `DmgDone` lines (`post`: after
the attack power or spell power term, the percent-done multiplier and the spell modifiers, before armor, critical strike and
the target's taken modifiers) against the reference player's normal hits on the boss (Warcraft Logs `unmitigatedAmount`,
the amount before armor). Medians.
usage: prehit_compare.py REF_HITS_JSON BOSS_ACTOR_ID DMGCALC_LOG"""
import json, re, statistics as st, sys
from collections import defaultdict
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
TAB = wowdb2.open_table("SpellName", directory=str(ROOT / "data" / "dbc" / "enUS"))
def name(s):
    r = TAB.by_id.get(s); return r["Name"] if r else f"spell {s}"
BOTS = {"Viadok": (1, "Monk-Brewmaster"), "Tuflashor": (2, "Druid-Feral"), "Kukokarn": (3, "Shaman-Restoration"),
        "Tretrarreis": (4, "Warrior-Arms"), "Saedragliax": (5, "Rogue-Outlaw")}
d = json.loads(Path(sys.argv[1]).read_text()); boss = int(sys.argv[2])
ref = defaultdict(list)
for e in d["events"]:
    if e.get("type") == "damage" and e.get("targetID") == boss and e.get("hitType") == 1:
        ref[(e["sourceID"], e["abilityGameID"], bool(e.get("tick")))].append(e.get("unmitigatedAmount", e["amount"]))
RE = re.compile(r"owner (\S+) spell (\d+) eff (\d+) type (\d+) school \d+ base -?\d+ sp (\d+) spcoef [\d.]+ ap (\d+) apcoef [\d.]+ flat -?\d+ pctDone ([\d.]+) pre (\d+) post (\d+) spellmodMul ([\d.]+)")
ours = defaultdict(list)
for line in Path(sys.argv[3]).read_text().splitlines():
    m = RE.search(line)
    if not m: continue
    owner = m.group(1)
    for k, v in BOTS.items():
        if owner.startswith(k): break
    else: continue
    ours[(v[0], int(m.group(2)), m.group(4) == "2")].append((int(m.group(9)), int(m.group(5)) or int(m.group(6)), float(m.group(7)), float(m.group(10))))
for key, (sid, label) in sorted(((v[0], v) for v in BOTS.values())):
    print(f"\n{label}")
    print(f"  {'ability':28s} {'tick':4s} {'ref n':>5s} {'ref unmit med':>13s} | {'ours n':>6s} {'ours post med':>13s} {'ap/sp':>5s} {'pctDone':>7s} {'spellmod':>8s} | ratio")
    keys = sorted({k for k in ref if k[0] == sid}, key=lambda k: -sum(ref[k]))[:14]
    for k in keys:
        r = ref[k]; o = ours.get((sid, k[1], k[2]))
        line = f"  {name(k[1])[:28]:28s} {'dot' if k[2] else '':4s} {len(r):5d} {st.median(r):13,.0f} |"
        if o:
            pm = st.median(x[0] for x in o)
            line += f" {len(o):6d} {pm:13,.0f} {st.median(x[1] for x in o):5.0f} {st.median(x[2] for x in o):7.3f} {st.median(x[3] for x in o):8.3f} | {pm / st.median(r):.2f}"
        print(line)
