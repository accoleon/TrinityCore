#!/usr/bin/env python3
"""ref_supplies.py [RUN...]: Spoiled Supplies 1234734 of the cached retail kills: raw hit, share let through, hits per member per cast."""
import importlib.machinery, importlib.util, sys, json, collections, statistics as st
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
l = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare")); s = importlib.util.spec_from_loader("mpc", l)
mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
for run in [int(x) for x in sys.argv[1:]] or [26582959, 27596246, 27681167, 27700909, 22980036]:
    rec = json.loads(next((ROOT / "docs/reference/mplus/den-of-nalorakk").glob(f"*{run}*.json")).read_text())
    ref = mpc.resolve_ref(str(run), cache); pull = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = pull["fight_start_s"], pull["fight_end_s"]
    pl = ref.players(); tk = [dict(e, s=ref.fs(e["timestamp"]) - lo) for e in ref.events("DamageTaken", "Friendlies", lo, hi, check=False)]
    hits = [e for e in tk if e.get("abilityGameID") == 1234734]; casts = []
    for e in hits:
        if not casts or e["s"] - casts[-1][0]["s"] > 15: casts.append([])
        casts[-1].append(e)
    print(f"\n{run} +{rec['mythic_level']} {hi - lo:.0f} s: {len(hits)} hits, raw median {st.median(e.get('unmitigatedAmount', 0) for e in hits) / 1e3:.0f}k, landed with absorbs median {st.median(e.get('amount', 0) + e.get('absorbed', 0) for e in hits) / 1e3:.0f}k")
    for c in casts:
        n = collections.Counter(e["targetID"] for e in c); w = sorted({round(e["s"], 1) for e in c})
        print(f"  {c[0]['s']:.1f} s: {len(c)} hits at {w}: " + ", ".join(f"{pl[a]['spec']} x{k}" for a, k in n.most_common() if a in pl))
