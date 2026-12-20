"""Pre-armor damage of a normal hit per ability after the target's taken modifiers, boss only on both sides.

The reference's unmitigatedAmount carries the target-side taken modifiers (Fazed, Mystic Touch, Colossus Smash, the
mastery taken bonuses), so ours is the `out` of the DmgTaken line that follows the DmgDone line, not DmgDone's `post`.
A script that sets the hit damage after both lines (Ferocious Bite / Ravage energy and combo points, the rolling periodic
carry added at the tick) is not in either; read those from the telemetry amounts.

Ours: a spells.dmgcalc `DmgDone` line counts only when the next line is the `DmgTaken` line of the same spell (the hit
landed; aura-application estimates have none) and its victim entry is one of VICTIMS (The Hoardmonger). Medians of `post`.
Reference: the reference player's normal hits (hitType 1) on BOSS_ACTOR, `unmitigatedAmount`. A spell is split by its tick
flag (dot) on both sides, so a DoT and its direct hit are separate rows. Ours also prints the pooled (every victim) median.
usage: prehit_boss.py REF_HITS_JSON BOSS_ACTOR_ID SERVER_LOG SUFFIX [VICTIM_ENTRY,...]"""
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
ref_path, boss, log, suffix = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
victims = {int(x) for x in (sys.argv[5] if len(sys.argv) > 5 else "241812,248710,261050").split(",")}
d = json.loads(Path(ref_path).read_text())
ref = defaultdict(list)
for e in d["events"]:
    if e.get("type") == "damage" and e.get("targetID") == boss and e.get("hitType") == 1:
        ref[(e["sourceID"], e["abilityGameID"], bool(e.get("tick")))].append(e.get("unmitigatedAmount", e["amount"]))
DONE = re.compile(r"DmgDone caster \d+ owner (\S+) spell (\d+) eff \d+ type (\d+) .* pre \d+ post (\d+) ")
TAKEN = re.compile(r"DmgTaken victim (\d+) spell (\d+) type (\d+) in \d+ takenMod \S+ out (\d+)")
pooled, onboss = defaultdict(list), defaultdict(list)
lines = Path(log).read_text(errors="replace").splitlines()
for i, line in enumerate(lines):
    m = DONE.search(line)
    if not m: continue
    owner = m.group(1)
    if not owner.endswith(suffix): continue
    for k, v in BOTS.items():
        if owner == k + suffix: break
    else: continue
    key = (v[0], int(m.group(2)), m.group(3) == "2")
    post = int(m.group(4))
    t = TAKEN.search(lines[i + 1]) if i + 1 < len(lines) else None
    if not t or t.group(2) != m.group(2): continue
    post = int(t.group(4))
    pooled[key].append(post)
    if int(t.group(1)) in victims:
        onboss[key].append(post)
for sid, label in sorted(BOTS.values()):
    print(f"\n{label}")
    print(f"  {'ability':28s} {'tick':4s} {'ref n':>5s} {'ref med':>9s} | {'boss n':>6s} {'boss med':>9s} {'ratio':>5s} | {'all n':>6s} {'all med':>9s} {'ratio':>5s}")
    keys = sorted({k for k in ref if k[0] == sid}, key=lambda k: -sum(ref[k]))[:16]
    for k in keys:
        r = st.median(ref[k]); b = onboss.get(k); a = pooled.get(k)
        row = f"  {name(k[1])[:28]:28s} {'dot' if k[2] else '':4s} {len(ref[k]):5d} {r:9,.0f} |"
        row += f" {len(b):6d} {st.median(b):9,.0f} {st.median(b) / r:5.2f} |" if b else f" {'':6s} {'':9s} {'':5s} |"
        row += f" {len(a):6d} {st.median(a):9,.0f} {st.median(a) / r:5.2f}" if a else ""
        print(row)
