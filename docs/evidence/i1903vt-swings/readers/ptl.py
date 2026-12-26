"""ptl.py RUN SECOND: the logged Death Knight and its healer from 10 s before to 5 s after a second: hits, heals, absorbs, casts."""
import sys, importlib.machinery, importlib.util
sys.dont_write_bytecode = True
ROOT = "/home/accoleon/wowmidnight/tools/mplus-compare"; sys.path.insert(0, ROOT)
ld = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/mplus-compare"); sp = importlib.util.spec_from_loader("mplus_compare", ld)
MC = importlib.util.module_from_spec(sp); sys.modules["mplus_compare"] = MC; ld.exec_module(MC)
cache = MC.WclCache(MC.runtime_root() / "cache" / "warcraftlogs")
run, T = sys.argv[1], float(sys.argv[2]); r = MC.resolve_ref(run, cache); pl = r.players(); act, ab = r.master()
dk = next(a for a, p in pl.items() if p["spec"] == "DeathKnight-Blood"); he = r.by_role("healer")[0]
n = lambda i: ab.get(i, str(i))
rows = []
for e in r.events("DamageTaken", "Friendlies", T-10, T+5, check=False):
    if e.get("targetID") == dk and (e.get("amount") or e.get("absorbed")): rows.append((r.fs(e["timestamp"]), f"HIT {act.get(e.get('sourceID'),{}).get('name')} {n(e['abilityGameID'])} raw {e.get('unmitigatedAmount')} health -{e.get('amount')} overkill {e.get('overkill')} absorbed {e.get('absorbed')} hp after {e.get('hitPoints')}/{e.get('maxHitPoints')} armor {e.get('armor')} buffs {'BONESHIELD' if '195181' in (e.get('buffs') or '') else 'no bone shield'}"))
for e in r.events("Healing", "Friendlies", T-1, T+5, check=False, extra_ok=True):
    if e.get("targetID") == dk: rows.append((r.fs(e["timestamp"]), f"   heal {e['type']} {pl.get(e.get('sourceID'),{}).get('spec')} {n(e.get('abilityGameID'))} {e.get('abilityGameID')} +{e.get('amount')} over {e.get('overheal')} absorbed {e.get('absorbed')} extra {n(e.get('extraAbilityGameID')) if e.get('extraAbilityGameID') else ''} hp {e.get('hitPoints')}"))
for e in r.events("Casts", "Friendlies", T-10, T+5, check=False):
    if e.get("sourceID") in (dk, he) and e["type"] == "cast" and e["abilityGameID"] != 1: rows.append((r.fs(e["timestamp"]), f"      CAST {pl[e['sourceID']]['spec']} {n(e['abilityGameID'])} {e['abilityGameID']} -> {pl.get(e.get('targetID'),{}).get('spec') or act.get(e.get('targetID'),{}).get('name')}" + (f" power {[(c['type'], c['amount']) for c in e.get('classResources') or []]}")))
for t, s in sorted(rows): print(f"{t:8.1f} {t-T:+5.1f} {s}")
