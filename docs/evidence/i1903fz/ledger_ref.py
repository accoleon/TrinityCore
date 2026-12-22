"""What the areas and throws of The Hoardmonger did to each member in the cached Warcraft Logs kills: Toxic Spores as stack-ticks (a tick's unmitigated amount over the kill's
one-stack tick), touches and cures, Spoiled Supplies and Bonespiked hits, Putrid Burst; a minute of fight and a member.   usage: ledger_ref.py kills.json"""
import collections, json, statistics as st, sys
TANKS = ("Blood", "Guardian", "Brewmaster", "Protection", "Vengeance")
def role(spec): return "tank" if any(x in spec for x in TANKS) else "healer" if any(x in spec for x in ("Restoration", "Holy", "Discipline", "Preservation", "Mistweaver")) else "dealer"
def main():
    rows = collections.defaultdict(list)
    for K in sorted(json.load(open(sys.argv[1])), key=lambda k: -k["level"]):
        pl = K["players"]; T = K["dur"]; out = {}
        tick = collections.defaultdict(list)
        for e in K["taken"]:
            if e["abilityGameID"] == 1234846 and str(e["targetID"]) in pl and e["t"] >= 0: tick[str(e["targetID"])].append((e["t"], (e.get("unmitigatedAmount") or 0)))
        spike = collections.defaultdict(list)                       # a Bonespiked hit has the size of one Toxic Spores stack (both 2 base points)
        for e in K["taken"]:
            if e["abilityGameID"] == 1235405 and e.get("unmitigatedAmount"): spike[str(e["targetID"])].append(e["unmitigatedAmount"])
        top = max((a for v in spike.values() for a in v), default=1); one = collections.defaultdict(lambda: top, {i: max(v) for i, v in spike.items()})
        n = collections.Counter(); supplies = [e["t"] for e in K["ecasts"] if e["abilityGameID"] == 1234233]; two = next((e["t"] for e in K["ecasts"] if e["abilityGameID"] == 1235076), 1e9)
        fell = sum(12 if t > two else 6 for t in supplies if t + 8 < T); r = {i: role(s) for i, s in pl.items()}
        for i, v in tick.items():
            for _, a in v: n[r[i], "stack"] += max(1, round(a / one[i])); n[r[i], "tick"] += 1
        for e in K["taken"]:
            i = str(e["targetID"])
            if i in pl and e["abilityGameID"] in (1234734, 1235405, 1245593): n[r[i], {1234734: "throw", 1235405: "spike", 1245593: "burst"}[e["abilityGameID"]]] += 1
        size = collections.Counter(r.values()); waves = 3 * sum(1 for t in supplies if t + 8 < T)
        line = " | ".join(f"{x} stack-ticks {n[x, 'stack']:3d} ticks {n[x, 'tick']:3d}, throws {n[x, 'throw']:2d}, spikes {n[x, 'spike']:2d}" for x in ("tank", "healer", "dealer"))
        all_ = sum(n[x, "stack"] for x in ("tank", "healer", "dealer")); print(f"{K['run']} +{K['level']} {T:.0f} s: mushrooms {fell}, stack-ticks a mushroom {all_ / fell:.1f}; {line}; Putrid Burst {sum(v for k, v in n.items() if k[1] == 'burst')}; hits a wave {sum(n[x, 'throw'] for x in ('tank', 'healer', 'dealer')) / waves:.2f}")
        if K["level"] >= 20: rows["tank"].append(n["tank", "stack"] / fell); rows["others"].append((n["healer", "stack"] + n["dealer", "stack"]) / fell); rows["spike4"].append((n["healer", "spike"] + n["dealer", "spike"]) / T * 60); rows["spiket"].append(n["tank", "spike"] / T * 60)
    print("+20 and more, a mushroom: tank", [round(x, 2) for x in rows["tank"]], "the four", [round(x, 2) for x in rows["others"]], "| Bonespiked hits a minute of fight: the four", [round(x, 1) for x in rows["spike4"]], "tank", [round(x, 1) for x in rows["spiket"]])
if __name__ == "__main__": main()
