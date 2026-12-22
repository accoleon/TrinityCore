#!/usr/bin/env python3
"""ref_bellows.py [RUN...]: every bellow of a cached retail kill, member by member: before mitigation, share let through at the hit and over the bleed,
absorbed, health before, lowest health, healing in the 10 s, the buffs that changed since the pull's plain hits, casts from 12 s before."""
import importlib.machinery, importlib.util, sys, json, re, collections
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
l = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare")); s = importlib.util.spec_from_loader("mpc", l)
mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
B = {1234681: "Ravenous", 1235125: "Hearty"}
runs = [int(x) for x in sys.argv[1:]] or [26582959, 27596246, 27681167, 27700909, 22980036]
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"); out = []
for run in runs:
    rec = json.loads(next((ROOT / "docs/reference/mplus/den-of-nalorakk").glob(f"*{run}*.json")).read_text())
    ref = mpc.resolve_ref(str(run), cache); pull = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = pull["fight_start_s"], pull["fight_end_s"]
    actors, ab = ref.master(); pl = ref.players()
    ev = lambda k, h="Friendlies", a=lo - 15, b=hi: [dict(e, s=ref.fs(e["timestamp"]) - lo) for e in ref.events(k, h, a, b, check=False)]
    tk, hl, ca = ev("DamageTaken"), ev("Healing"), ev("Casts"); bu = ev("Buffs")
    print(f"\n## {run} +{rec['mythic_level']} {hi - lo:.0f} s  events: taken {len(tk)} heal {len(hl)} casts {len(ca)} buffs {len(bu)}")
    hits = [e for e in tk if e.get("abilityGameID") in B]; times = []
    for e in hits:
        if not e.get("tick") and (not times or e["s"] - times[-1] > 15): times.append(e["s"])
    for n, t in enumerate(times, 1):
        print(f"\nbellow {n} at {t:.1f} s ({B[next(e['abilityGameID'] for e in hits if e['s'] == t)]})")
        for a, p in sorted(pl.items(), key=lambda x: x[1]["role"]):
            m = [e for e in hits if e["targetID"] == a and t - .5 <= e["s"] <= t + 11]
            if not m: continue
            d = [e for e in m if not e.get("tick")]; k = [e for e in m if e.get("tick")]; un = lambda L: sum(e.get("unmitigatedAmount", 0) for e in L); la = lambda L: sum(e.get("amount", 0) + e.get("absorbed", 0) + e.get("overkill", 0) for e in L)
            allt = [e for e in tk if e["targetID"] == a and t - .5 <= e["s"] <= t + 11]
            hp = [(x[0] - lo - t, x[4], x[5]) for x in ref.positions().get(f"{a}.0", []) if -3 <= x[0] - lo - t <= 11 and x[5]]
            b4 = [h for h in hp if h[0] < 0]; aft = [h for h in hp if h[0] >= 0]
            h = [e for e in hl if e["targetID"] == a and t <= e["s"] <= t + 10.5]
            bf = {int(x) for e in d for x in (e.get("buffs") or "").split(".") if x}
            cast = [f"{ab.get(e['abilityGameID'])}@{e['s'] - t:+.0f}" for e in ca if e["sourceID"] == a and e["type"] == "cast" and t - 10 <= e["s"] <= t + 8 and e["abilityGameID"] in DEF] if (DEF := {int(x) for x in open(Path(__file__).parent / "defensives.txt").read().split() if x.isdigit()}) else []
            r = dict(run=run, n=n, t=t, a=a, spec=p["spec"], un_hit=un(d), un_tick=un(k), through_hit=la(d) / max(1, un(d)), through_tick=la(k) / max(1, un(k)), landed=la(m), absorbed=sum(e.get("absorbed", 0) for e in m),
                     other=la([e for e in allt if e not in m]), before=b4[-1][1] if b4 else None, max=max((x[2] for x in hp), default=0), low=min((x[1] for x in aft), default=0),
                     heal=sum(e.get("amount", 0) for e in h if e["type"] == "heal"), buffs=sorted(ab.get(x, str(x)) + f" {x}" for x in bf if x in DEF), casts=cast)
            out.append(r); f = lambda x: f"{x / 1e3:.0f}" if x is not None else "-"
            print(f"  {p['spec']:22} raw {f(r['un_hit'])}+{f(r['un_tick'])} through {r['through_hit']:.2f}/{r['through_tick']:.2f} landed {f(r['landed'])} (absorbed {f(r['absorbed'])}) other {f(r['other'])} | health {f(r['before'])} of {f(r['max'])}, lowest {f(r['low'])}, healed {f(r['heal'])} | {', '.join(r['buffs'])} | {', '.join(cast)}")
if len(sys.argv) < 2: json.dump(out, open("/home/accoleon/wowmidnight-runtime/scratch/i1903gh/ref.json", "w"))
