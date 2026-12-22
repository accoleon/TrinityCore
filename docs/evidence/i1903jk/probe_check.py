#!/usr/bin/env python3
"""Compare a `bots talentprobe` file with the client data: every effect of every entry.

probe_check.py OUT.json talentprobe-<bot>.jsonl...
For a spell modifier or a stat aura the expected change is the effect's own amount; it is proven when at least one number of
the player or of a spell moved by it. Everything else is listed for the fight table.
"""
import json, re, sys
from collections import Counter, defaultdict
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
D = "/home/accoleon/wowmidnight/data/dbc/enUS"
op = lambda t: wowdb2.open_table(t, directory=D)
EFF = defaultdict(dict)
first = lambda v: v[0] if isinstance(v, (list, tuple)) else v
def loadeff():
    for x in op("SpellEffect").records:
        if x.get("DifficultyID") != 0: continue
        r = {"SpellID": x.parent_id, "EffectIndex": x.get("EffectIndex"), "Effect": x.get("Effect"), "EffectAura": x.get("EffectAura"),
             "EffectBasePoints": x.get("EffectBasePoints"), "EffectMiscValue1": first(x.get("EffectMiscValue1")), "trigger": x.get("EffectTriggerSpell")}
        if r.get("DifficultyID", 0) == 0:
            EFF[r["SpellID"]][r["EffectIndex"]] = r
loadeff()
KEYS = {0: ["damage", "heal", "value", "melee"], 22: ["damage", "heal", "value"], 1: ["duration_ms"], 2: ["op.threat"], 3: ["e0.value"], 12: ["e1.value"], 23: ["e2.value"],
        32: ["e3.value"], 33: ["e4.value"], 8: ["value"], 4: ["op.proc_charges"], 5: ["range"], 6: ["radius"], 7: ["crit_add"], 9: ["op.pushback"], 10: ["cast_ms"],
        11: ["cooldown_ms", "charge_ms"], 13: ["op.target_resistance"], 14: ["cost."], 34: ["cost."], 39: ["cost."], 15: ["crit_damage", "crit_heal"], 16: ["op.hit"],
        17: ["chain"], 18: ["op.proc_chance"], 19: ["period_ms"], 20: ["op.chain_amplitude"], 21: ["gcd_ms"], 24: ["damage", "heal"], 26: ["ppm", "op.proc_frequency"],
        27: ["op.amplitude"], 28: ["op.dispel"], 30: ["op.cost_on_miss"], 31: ["op.doses"], 35: ["op.jump"], 36: ["op.area_triggers"], 37: ["max_stacks"],
        38: ["op.proc_cooldown"], 40: ["op.max_targets"]}
MOD = {107: "flat", 108: "pct", 218: "pct", 219: "flat"}
def close(a, b, tol): return abs(a - b) <= tol
out = []
for path in sys.argv[2:]:
    rows = [json.loads(l) for l in open(path)]
    noise = Counter(k for r in rows for k in r["not_restored"])
    noise = {k for k, n in noise.items() if n > 8}
    for r in rows:
        diff = {k: v for k, v in r["diff"].items() if k not in noise}
        rec = dict(bot=re.sub(r".*talentprobe-|\.jsonl", "", path), spell=r["spell"], name=r["name"], kind=r["kind"], rank=r["rank"], effects=[],
                   not_restored={k: v for k, v in r["not_restored"].items() if k not in noise}, auras_gone=[a for a in r["auras_gone"] if a != r["spell"]])
        used = set()
        for i, e in sorted(EFF[r["spell"]].items()):
            aura, amount, misc = e["EffectAura"], e["EffectBasePoints"], e["EffectMiscValue1"] if "EffectMiscValue1" in e else 0
            amount = r["amounts"].get(str(i), amount)
            got, status = [], "manual"
            own = diff.get(f"spell.{r['spell']}.e{i}.value")
            if aura in MOD:
                # amount after rank curves: the aura total of the type moved by it only with one effect of the type, so try rank multiples
                cands = {amount}
                for k, (a, b) in diff.items():
                    if not k.startswith("spell.") or not any(x in k for x in KEYS.get(misc, ["?"])):
                        continue
                    for amt in cands:
                        if not amt: continue
                        if MOD[aura] == "pct":
                            ok = b and close(a / b, 1 + amt / 100, 0.004) or (not b and not a)
                        else:
                            f = 1000 if "op." in k else 1
                            d = a - b
                            if misc in (15,): ok = b and close((a - b) / 1e6 * 100, amt, 0.6) or close((a-b)/1e6*100, amt*2, .6)
                            else: ok = close(d, amt, max(0.011, abs(amt) * .004)) or close(d, amt / 10, 0.011)
                        if ok:
                            got.append((k, a, b)); used.add(k); break
                    else:
                        used.add(k) if False else None
                status = "proven" if got else "no-change"
            elif aura or e["Effect"]:
                status = "manual" if aura in (4, 226, 42, 0) else "stat"
            rec["effects"].append(dict(i=i, effect=e["Effect"], aura=aura, amount=amount, misc=misc, status=status, got=got[:6], n=len(got)))
        rec["rest"] = {k: v for k, v in diff.items() if k not in used and not k.startswith("aura_type.4") and k != f"spell.{r['spell']}.known"}
        out.append(rec)
json.dump(out, open(sys.argv[1], "w"), indent=0)
for bot in sorted({r["bot"] for r in out}):
    c = Counter()
    for r in out:
        if r["bot"] == bot:
            st = {e["status"] for e in r["effects"]}
            c["all proven" if st <= {"proven"} else "+".join(sorted(st))] += 1
    print(bot, dict(c))
