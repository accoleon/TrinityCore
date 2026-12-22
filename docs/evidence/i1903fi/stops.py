"""stops.py: what makes the need of one creature fall in a large gather, by creatures alive, the five references of +21 and more and ours: swings at the tank a creature-second
(dodged and missed ones counted), the part of them that lands, health lost a landed swing; casts begun and finished a creature-second; interrupts; the party's
area stuns, knocks and slows a minute (its casts of STOPS); the raw size of a stopped cast (the mean damage of a finished one on all members)."""
import collections, json, pickle, sys, statistics as st
import ours_need as O, pack_lib as L
STOPS = {119381: "Leg Sweep", 116844: "Ring of Peace", 46968: "Shockwave", 107570: "Storm Bolt", 192058: "Capacitor Totem", 51490: "Thunderstorm", 99: "Incapacitating Roar", 5211: "Mighty Bash", 408: "Kidney Shot", 2094: "Blind", 1776: "Gouge",
    30283: "Shadowfury", 179057: "Chaos Nova", 221562: "Asphyxiate", 207167: "Blinding Sleet", 853: "Hammer of Justice", 132469: "Typhoon", 102793: "Ursol's Vortex", 61391: "Typhoon", 5246: "Intimidating Shout", 324312: "Clash", 202137: "Sigil of Silence", 207684: "Sigil of Misery", 197214: "Sundering", 51485: "Earthgrab Totem", 115750: "Blinding Light", 113724: "Ring of Frost", 31661: "Dragon's Breath", 108199: "Gorefiend's Grasp", 1856: "", 102359: "Mass Entanglement", 385952: "Shield Charge", 393763: "", 372048: ""}
bk = lambda n: "15+" if n >= 15 else "11-14" if n >= 11 else "7-10" if n >= 7 else "4-6" if n >= 4 else "1-3"
C = collections.defaultdict(collections.Counter); SP = collections.defaultdict(collections.Counter); FIN = collections.defaultdict(collections.Counter)
cache = L.mpc.WclCache(L.RT / "cache" / "warcraftlogs")
for sel in ("26582959", "27596246", "27681167", "27700909", "22980036"):
    r = L.mpc.resolve_ref(sel, cache); s = L.ref(sel); hi = min(s.hi, 260); al = L.alive_at(s); pl = r.players(); act, ab = r.master()
    for side in ({"26582959": "+24", } .get(sel), "refs 21-25"):
        if not side: continue
        for sec, n in al.items():
            if sec < hi and n: C[side, bk(n)]["cs"] += n; C[side, bk(n)]["s"] += 1
        for e in r.events("DamageTaken", "Friendlies", 0, hi):
            n = al.get(int(r.fs(e["timestamp"])), 0); t = e.get("targetID")
            if not n or t not in pl: continue
            c = C[side, bk(n)]; tank = pl[t]["role"] == "tank"
            if tank and e["abilityGameID"] == 1: c["swing"] += 1; c["land"] += e.get("amount", 0) + e.get("absorbed", 0) > 0; c["lost"] += e.get("amount", 0); c["raw"] += e.get("unmitigatedAmount", 0)
            elif e["abilityGameID"] != 124255 and e.get("sourceID") not in pl: c["spell others" if not tank else "spell tank"] += e.get("amount", 0); FIN[side, e["abilityGameID"]]["dmg"] += e.get("unmitigatedAmount", 0) or e.get("amount", 0)
        for e in r.events("Casts", "Enemies", 0, hi):
            n = al.get(int(r.fs(e["timestamp"])), 0)
            if n: C[side, bk(n)]["begun" if e["type"] == "begincast" else "finished"] += 1; SP[side, bk(n)][(ab.get(e["abilityGameID"]), e["type"])] += 1; FIN[side, e["abilityGameID"]][e["type"]] += 1
        for e in r.events("Interrupts", "Friendlies", 0, hi):
            n = al.get(int(r.fs(e["timestamp"])), 0)
            if n: C[side, bk(n)]["interrupt"] += 1
        for e in r.events("Casts", "Friendlies", 0, hi):
            n = al.get(int(r.fs(e["timestamp"])), 0)
            if n and e["type"] == "cast" and e["abilityGameID"] in STOPS: C[side, bk(n)]["stop"] += 1; SP[side, "stops"][STOPS[e["abilityGameID"]]] += 1
for k in O.SETS:
    for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb")):
        n = int(f["o"]["fight_s"]) + 1; a = O.alive(f["life"], n); end = min([d[1] for d in f["deaths"]] or [n]); tank = [m for m, r in f["role"].items() if r == "t"]
        for s in range(int(min(end, n))):
            if a[s]: C["ours", bk(a[s])]["cs"] += a[s]; C["ours", bk(a[s])]["s"] += 1
        for t in f["taken"]:
            if t[0] < end and int(t[0]) < len(a) and a[int(t[0])]:
                c = C["ours", bk(a[int(t[0])])]
                if t[1] in tank and t[3] == 0 and t[2]: c["swing"] += 1; c["land"] += t[4] + t[5] > 0; c["lost"] += t[4]
                elif t[2] and t[3] != 124255: c["spell others" if t[1] not in tank else "spell tank"] += t[4]
        for t, m, sp in f["casts"]:
            if t < end and 0 <= int(t) < len(a) and a[int(t)] and sp in STOPS: C["ours", bk(a[int(t)])]["stop"] += 1; SP["ours", "stops"][STOPS[sp]] += 1
print("side, alive: seconds | swings a creature-second, landed %, k lost a landed swing | spell loss k a creature-second tank / others | casts begun without / finished a creature-minute, interrupts a creature-minute | stops a minute")
for k, c in sorted(C.items()):
    cs = c["cs"]; print(f"{k[0]:10s} {k[1]:6s} {c['s']:6d} | {c['swing'] / cs:.2f} {100 * c['land'] / max(c['swing'], 1):3.0f}% {c['lost'] / max(c['land'], 1) / 1e3:4.0f} | {c['spell tank'] / cs / 1e3:5.1f} {c['spell others'] / cs / 1e3:5.1f} | {60 * c['begun'] / cs:.1f} {60 * c['finished'] / cs:.1f} {60 * c['interrupt'] / cs:.2f} | {60 * c['stop'] / c['s']:.1f}")
for s in ("+24", "refs 21-25", "ours"): print(s, dict(SP[s, "stops"].most_common(12)))
act, ab = L.mpc.resolve_ref("26582959", cache).master()
print("+24 per ability: begun, finished, raw damage on all members per finished cast (k)")
for (s, a), c in sorted(FIN.items(), key=lambda x: -x[1]["dmg"]):
    if s == "+24" and (c["begincast"] or c["cast"]): print("  ", ab.get(a), a, c["begincast"], c["cast"], round(c["dmg"] / max(c["cast"], 1) / 1e3))
