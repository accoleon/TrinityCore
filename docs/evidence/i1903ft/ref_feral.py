"""The defensive casts of the reference Ferals at the three bosses of Den of Nalorakk, from the local Warcraft Logs cache: when, health at the cast, the largest hit in
the 3 s after it and the damage taken in the 6 s after it.     usage: uv run --with click --with rich --with zstandard python ref_feral.py"""
import importlib.machinery, importlib.util, json
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight"); loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); loader.exec_module(mpc)
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
KEEP = {22812: "Barkskin", 61336: "Survival Instincts", 5487: "Bear Form", 22842: "Frenzied Regeneration", 192081: "Ironfur", 8936: "Regrowth", 108238: "Renewal"}
for path in sorted((ROOT / "docs/reference/mplus/den-of-nalorakk").glob("*.json")):
    rec = json.loads(path.read_text())
    try: ref = mpc.resolve_ref(str(rec["run_id"]), cache); players = ref.players()
    except (mpc.Fail, StopIteration): continue
    me = [k for k, v in players.items() if v["spec"] == "Druid-Feral"]
    if not me: continue
    names = {str(k): v for k, v in ref.master()[1].items()}
    for enc, boss in ((3207, "The Hoardmonger"), (3208, "Sentinel of Winter"), (3209, "Nalorakk")):
        pull = next((p for p in rec["pulls"] if p["wow_encounter_id"] == enc), None)
        if not pull: continue
        lo, hi = pull["fight_start_s"], pull["fight_end_s"]
        try: casts, taken = ref.events("Casts", "Friendlies", lo, hi), [e for e in ref.events("DamageTaken", "Friendlies", lo, hi) if e.get("targetID") == me[0]]
        except mpc.Fail as err: print(rec["run_id"], boss, err); continue
        print(f"== {rec['run_id']} +{rec['mythic_level']} {boss}, {hi - lo:.0f} s")
        for e in casts:
            name = KEEP.get(e.get("abilityGameID")) or next((n for n in (names.get(str(e.get("abilityGameID"))) or "",) if "Healthstone" in n or "Healing Potion" in n or "Health Potion" in n), None)
            if e.get("sourceID") != me[0] or e.get("type") != "cast" or not name: continue
            t = ref.fs(e["timestamp"]); after = [(ref.fs(x["timestamp"]) - t, (x.get("amount") or 0) + (x.get("absorbed") or 0), names.get(str(x["abilityGameID"]))) for x in taken if 0 <= ref.fs(x["timestamp"]) - t < 6]
            big = max((x for x in after if x[0] < 3), key=lambda x: x[1], default=(0, 0, "-"))
            print(f"  {t - lo:6.1f} {name:22} at {100 * (e.get('hitPoints') or 0) / max(1, e.get('maxHitPoints') or 1):3.0f}%; then {big[2]} {big[1] / 1e3:.0f}k after {big[0]:.1f} s; {sum(x[1] for x in after) / 1e3:.0f}k in 6 s")
