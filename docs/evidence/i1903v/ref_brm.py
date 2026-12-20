"""The reference Brewmaster's damage in The Hoardmonger window of Rq8vjW6TXLaMwYPA#1: per ability (all targets) its share,
hits, median unmitigated normal hit; and the share of its damage events each of its own buffs is up on (the `buffs` field).
usage: ref_brm.py REF_HITS_JSON [ACTOR_ID]"""
import json, statistics as st, sys
from collections import Counter, defaultdict
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
TAB = wowdb2.open_table("SpellName", directory=str(ROOT / "data" / "dbc" / "enUS"))
def name(s):
    r = TAB.by_id.get(s); return r["Name"] if r else f"spell {s}"
d = json.loads(Path(sys.argv[1]).read_text()); me = int(sys.argv[2]) if len(sys.argv) > 2 else 1
ev = [e for e in d["events"] if e.get("type") == "damage" and e.get("sourceID") == me]
tot = sum(e["amount"] + e.get("absorbed", 0) for e in ev)
win = (d["window"][1] - d["window"][0]) / 1000
by = defaultdict(list)
for e in ev:
    by[(e["abilityGameID"], bool(e.get("tick")))].append(e)
print(f"window {win:.1f} s, {len(ev)} damage events, {tot:,} damage, {tot/win:,.0f}/s")
print(f"{'ability':28s} {'id':>8s} {'tick':4s} {'n':>4s} {'share':>6s} {'per s':>8s} {'normal unmit med':>16s} {'crit%':>5s} {'targets':>7s}")
for k, es in sorted(by.items(), key=lambda kv: -sum(e['amount'] for e in kv[1])):
    s = sum(e["amount"] + e.get("absorbed", 0) for e in es)
    nh = [e.get("unmitigatedAmount", e["amount"]) for e in es if e.get("hitType") == 1]
    cr = sum(1 for e in es if e.get("hitType") == 2) / len(es)
    print(f"{name(k[0])[:28]:28s} {k[0]:8d} {'dot' if k[1] else '':4s} {len(es):4d} {s/tot:6.1%} {s/win:8,.0f} {st.median(nh) if nh else 0:16,.0f} {cr:5.0%} {len({e['targetID'] for e in es}):7d}")
up = Counter()
for e in ev:
    for b in str(e.get("buffs", "")).split("."):
        if b: up[int(b)] += 1
print("\nbuff up on the share of its damage events")
for b, n in up.most_common(45):
    print(f"  {b:8d} {name(b)[:34]:34s} {n/len(ev):5.0%}")
