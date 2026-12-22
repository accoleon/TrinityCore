#!/usr/bin/env python3
"""The Hoardmonger with the carried packs, per reference and BIN seconds from BEFORE to AFTER: damage on the tank and on the others by source (unmitigated, and
landed = amount + absorbed without Stagger's ticks), lowest health, healing on the party where the log pages are cached, creatures alive, the
dealers' damage with the share on the boss, interrupts and stuns. Usage: load.py REF.json [BIN=10] [AFTER=100]"""
import collections, json, sys
KIND = {241812: "boss", 241809: "yearling", 241814: "tender", 241813: "gatherer", 241808: "matriarch"}
STAGGER = 124255
def tank_of(k):
    n = k["npc"]; c = collections.Counter(str(e["targetID"]) for e in k["ev"]["DamageTakenF"] if e.get("abilityGameID") == 1 and n.get(str(e.get("sourceID")), [0])[0] == 241812)
    return c.most_common(1)[0][0]
def kind(k, a): return KIND.get((k["npc"].get(str(a)) or [0])[0])
def main():
    B, A = (int(x) for x in (sys.argv[2:] + ["10", "100"][len(sys.argv) - 2:]))
    for k in sorted(json.load(open(sys.argv[1])), key=lambda k: k["level"]):
        T = tank_of(k); P = k["players"]; ab = k["abilities"]; pets = k["pets"]
        r = collections.defaultdict(float); low = collections.defaultdict(lambda: 1.0); life = {}
        for e in k["ev"]["DamageTakenF"]:
            if e["type"] != "damage" or str(e["targetID"]) not in P: continue
            b = int(e["t"] // B); me = str(e["targetID"]) == T
            if e.get("maxHitPoints") and e.get("resourceActor") == 2: low[b, me] = min(low[b, me], e["hitPoints"] / e["maxHitPoints"])
            if e["abilityGameID"] == STAGGER: r[b, "staggertick"] += e.get("amount", 0) + e.get("absorbed", 0); continue
            s = "boss" if kind(k, e.get("sourceID")) == "boss" else "pack" if kind(k, e.get("sourceID")) else "other"
            r[b, me, s, "u"] += e.get("unmitigatedAmount", 0) or 0; r[b, me, s, "l"] += e.get("amount", 0) + e.get("absorbed", 0)
        for e in k["ev"]["DamageDoneF"]:
            q = kind(k, e.get("targetID"))
            if e["type"] != "damage" or not q: continue
            i = (q, e.get("targetInstance", 0)); life.setdefault(i, [e["t"], e["t"]])[1] = e["t"]
            d = e.get("amount", 0) + e.get("absorbed", 0); r[int(e["t"] // B), "done"] += d
            if q == "boss": r[int(e["t"] // B), "bossdone"] += d
        for e in k["ev"].get("HealingF", []):
            if str(e.get("targetID")) in P and e["type"] in ("heal", "absorbed"): r[int(e["t"] // B), "heal", str(e["targetID"]) == T] += e.get("amount", 0)
        kicks = collections.defaultdict(list); cc = collections.defaultdict(list)
        for e in k["ev"].get("InterruptsF", []):
            kicks[int(e["t"] // B)].append(f"{P.get(str(e['sourceID']), P.get(str(pets.get(str(e['sourceID']))), '?')).split('-')[1][:5]}>{kind(k, e.get('targetID'))}:{ab.get(str(e.get('extraAbilityGameID')), e.get('extraAbilityGameID'))}")
        print(f"\n+{k['level']} {k['dur']:.0f} s, tank {P[T]}; M/s per {B} s\n    s | tank unmit boss+pack | landed boss+pack+other | low % | others landed boss+pack+other | low % | heal tank+others | alive | dealt (boss share) | interrupts")
        for b in range(-30 // B, A // B):
            t0, t1 = b * B, b * B + B; g = lambda *x: r[(b, *x)] / B / 1e6
            alive = collections.Counter(q for (q, _), (a, z) in life.items() if a < t1 and z >= t0 and q != "boss")
            print(f"  {t0:4d} | {g(True,'boss','u'):.2f}+{g(True,'pack','u'):.2f} | {g(True,'boss','l'):.2f}+{g(True,'pack','l'):.2f}+{g(True,'other','l'):.2f} | {100*low[b,True]:3.0f} | "
                  f"{g(False,'boss','l'):.2f}+{g(False,'pack','l'):.2f}+{g(False,'other','l'):.2f} | {100*low[b,False]:3.0f} | {g('heal',True):.2f}+{g('heal',False):.2f} | {sum(alive.values())} | "
                  f"{g('done'):.2f} ({100*r[b,'bossdone']/max(1,r[b,'done']):.0f}%) | {' '.join(kicks[b])}")
if __name__ == "__main__": main()
