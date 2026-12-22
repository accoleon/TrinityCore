"""What the tanks of the cached Den of Nalorakk kills of +20 or more used at a boss, when, at what health, and what hit in the 5 s after; the healer's externals and raid
cooldowns with it. From the local Warcraft Logs cache (tools/mplus-compare).
usage: uv run --with click --with rich --with zstandard python ref_tank.py > ref-tank.txt"""
import importlib.machinery, importlib.util, json
from collections import defaultdict
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight"); loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); loader.exec_module(mpc)
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
TANK = {115203: "Fortifying Brew", 1241059: "Celestial Infusion", 322507: "Celestial Brew", 119582: "Purifying Brew", 132578: "Invoke Niuzao", 115399: "Black Ox Brew",
        61336: "Survival Instincts", 22812: "Barkskin", 102558: "Incarnation", 200851: "Rage of the Sleeper", 22842: "Frenzied Regeneration", 80313: "Pulverize", 204066: "Lunar Beam",
        48707: "Anti-Magic Shell", 48792: "Icebound Fortitude", 55233: "Vampiric Blood", 49028: "Dancing Rune Weapon", 219809: "Tombstone", 194844: "Bonestorm", 51052: "Anti-Magic Zone", 49039: "Lichborne"}
PARTY = {98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 97462: "Rallying Cry", 114050: "Ascendance", 114052: "Ascendance", 31821: "Aura Mastery", 6940: "Blessing of Sacrifice", 1022: "Blessing of Protection",
         633: "Lay on Hands", 196718: "Darkness", 200652: "Tyr's Deliverance", 375576: "Divine Toll", 207399: "Ancestral Protection Totem", 204018: "Blessing of Spellwarding"}
BIG = 0.35      # a hit is named when it is this share of the tank's maximum health before Stagger and absorbs, after armor
for path in sorted((ROOT / "docs/reference/mplus/den-of-nalorakk").glob("*.json"), key=lambda p: json.loads(p.read_text())["mythic_level"]):
    rec = json.loads(path.read_text())
    if rec["mythic_level"] < 20: continue
    try: ref = mpc.resolve_ref(str(rec["run_id"]), cache); players = ref.players()
    except (mpc.Fail, StopIteration) as err: print(rec["run_id"], rec["mythic_level"], "not cached", err); continue
    tanks = {n["spec"] for n in rec["roster"] if n["role"] == "tank"}; me = [k for k, v in players.items() if v["spec"].split("-")[-1] in tanks]
    if not me: print(rec["run_id"], "no tank", [v["spec"] for v in players.values()]); continue
    me = me[0]; names = {str(k): v for k, v in ref.master()[1].items()}
    for enc, boss in ((3209, "Nalorakk"), (3208, "Sentinel of Winter"), (3207, "The Hoardmonger")):
        pull = next((p for p in rec["pulls"] if p["wow_encounter_id"] == enc), None)
        if not pull: continue
        lo, hi = pull["fight_start_s"], pull["fight_end_s"]
        try: casts, taken = ref.events("Casts", "Friendlies", lo, hi), [e for e in ref.events("DamageTaken", "Friendlies", lo, hi) if e.get("targetID") == me and e["type"] == "damage"]
        except mpc.Fail as err: print(rec["run_id"], boss, err); continue
        print(f"== {boss} +{rec['mythic_level']} {rec['run_id']} {players[me]['spec']}, {hi - lo:.0f} s")
        hits = [(ref.fs(e["timestamp"]) - lo, (e.get("amount") or 0) + (e.get("absorbed") or 0), e.get("maxHitPoints") or 0, names.get(str(e["abilityGameID"])) or str(e["abilityGameID"])) for e in taken if e["abilityGameID"] != 124255]
        mx = sorted(h[2] for h in hits if h[2]); mx = mx[len(mx) // 2] if mx else 1; big = [h for h in hits if h[1] >= BIG * mx]; by = defaultdict(list)
        for h in big: by[h[3]].append(h)
        print("   hits of", f"{BIG:.0%}+ of {mx / 1e3:.0f}k:", "; ".join(f"{k} {len(v)} x {sum(x[1] for x in v) / len(v) / mx:.0%}" + (" at " + " ".join(f"{x[0]:.0f}" for x in v) if len(v) <= 12 else "") for k, v in by.items()))
        rows = defaultdict(list); stand = []
        for e in casts:
            i = e.get("abilityGameID"); t = ref.fs(e["timestamp"]) - lo
            if e.get("type") != "cast": continue
            n = names.get(str(i)) or ""; label = TANK.get(i) if e.get("sourceID") == me else None
            if e.get("sourceID") == me and ("Healthstone" in n or "Health Potion" in n or "Healing Potion" in n): label = n
            if e.get("sourceID") != me and i in PARTY and (i in (98008, 108280, 97462, 114052, 31821, 196718) or e.get("targetID") == me): label = PARTY[i] + " (" + (players.get(e.get("sourceID")) or {"spec": "?"})["spec"].split("-")[-1] + ")"
            if not label: continue
            pct = 100 * (e.get("hitPoints") or 0) / max(1, e.get("maxHitPoints") or 1) if e.get("sourceID") == me else None
            nxt = next((h for h in big if 0 <= h[0] - t <= 8), None); rows[label].append(f"{t:.0f}" + (f"@{pct:.0f}%" if pct else "") + (f">{nxt[3].split()[-1]}+{nxt[0] - t:.0f}" if nxt else ""))
        for k, v in rows.items(): print(f"   {k:30}", " ".join(v))
