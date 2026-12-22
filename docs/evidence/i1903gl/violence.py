"""violence.py: Fueled by Violence (Arms Warrior) with its overhealing, over the damage Deep Wounds and the Warrior's other bleeds did in the same time, before The Hoardmonger: the stored runs with an Arms Warrior and a complete healing log
(26582959), the others on the seconds their cached healing covers, and ours. Run as extract_ref.py."""
import sys; from pathlib import Path
H = Path(__file__).resolve().parent; sys.path[:0] = [str(H.parent / "i1903eu"), str(H.parent / "i1903eh/readers")]
import ref_casts as RC
from common import *
c = RC.mc.WclCache(RC.mc.runtime_root() / "cache" / "warcraftlogs")
for sel in ("26582959", "27596246", "27700909", "27681167", "22980036"):
    r = RC.mc.resolve_ref(sel, c); a, ab = r.master(); nm = lambda i: (ab.get(i) or {}).get("name", i) if isinstance(ab.get(i), dict) else ab.get(i, i); pl = r.players(); w = [i for i, p in pl.items() if p["spec"].startswith("Warrior-Arms")]
    if not w: continue
    he = [e for e in r.events("Healing", "Friendlies", check=False) if e.get("sourceID") == w[0] and nm(e.get("abilityGameID")) == "Fueled by Violence"]; hoard = ref(sel).hoard
    he = [e for e in he if r.fs(e["timestamp"]) < hoard]
    if not he: print(sel, "no Fueled by Violence row"); continue
    t0, t1 = r.fs(he[0]["timestamp"]) - 1, r.fs(he[-1]["timestamp"]) + .5; D = collections.Counter(); n = collections.Counter()
    for e in r.events("DamageDone", "Friendlies", check=False):
        if e.get("sourceID") == w[0] and t0 <= r.fs(e["timestamp"]) <= t1: k = (nm(e["abilityGameID"]), e["abilityGameID"], bool(e.get("tick"))); D[k] += (e.get("amount") or 0) + (e.get("absorbed") or 0); n[k] += 1
    raw = sum((e.get("amount") or 0) + (e.get("overheal") or 0) for e in he); gaps = [r.fs(b["timestamp"]) - r.fs(a["timestamp"]) for a, b in zip(he, he[1:])]
    print(sel, f"{t0:.0f}-{t1:.0f} s heals {len(he)} spell {he[0]['abilityGameID']} raw {raw / 1e3:.0f}k effective {sum(e.get('amount') or 0 for e in he) / 1e3:.0f}k, s between {q(gaps)}", {k: f"{v / 1e3:.0f}k ratio {raw / v:.2f}" for k, v in D.items() if k[0] in ("Deep Wounds", "Rend", "Fatal Mark", "Bloodletting", "Mortal Wounds") or k[2]})
W = {"dw": 0, "h": 0, "o": 0}; D = collections.Counter(); hs = collections.Counter(); n = 0; T = []
for x in P24:
    r = ours(x); g = [i for i, z in r.role.items() if z == "Arms"][0]
    for t, a, k, _, _, p in r.d["ev"]:
        if a != g or not 0 < t < r.hoard: continue
        if k == "damage/done": D[p["spell"]] += p["amount"] or 0
        if k == "heal/done" and p["target_guid"].endswith(f"{g:08X}"): hs[p["spell"]] += p["amount"]; T += [(x, t)] if p["spell"] == 383104 else []
print("ours: heals", hs.most_common(8)); print("ours: damage", D.most_common(14)); print("Deep Wounds 262115", D[262115], "Fueled 383104", hs[383104], "ratio", hs[383104] / max(1, D[262115]), "s between", q([b[1] - a[1] for a, b in zip(T, T[1:]) if a[0] == b[0]]))
