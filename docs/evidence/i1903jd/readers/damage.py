"""Damage of each member, by target and by part of the cycle, beside the reference.
usage: damage.py REF_POS_JSON DB RUN [ENCOUNTER_NAME] [ID,ID...]. The parts of one 63.1 s cycle: open (0 to 25.2 s: no core), cores (while a Shivercore lives),
after (the rest up to 50.6), storm (50.6 to 63.1). Damage in millions, M per second of that part in brackets."""
import sys, os, collections as C, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
from ours import load, role
CLS = {"Monk": "Brew", "Shaman": "Resto", "Druid": "Feral", "Warrior": "Arms", "Rogue": "Outlaw"}
def part(t, cores):
    if any(a <= t <= b for a, b in cores): return "cores"
    c = t % 63.1
    return "storm" if c >= 50.6 else "open" if c < 25.2 else "after"
def show(name, length, dmg, cores, casts):
    sec = C.Counter()
    for i in range(int(length * 10)): sec[part(i / 10, cores)] += .1
    print(f"== {name} {length:.0f} s; seconds " + " ".join(f"{k} {sec[k]:.0f}" for k in ("open", "cores", "after", "storm")) + "; cores alive " + " ".join(f"{a:.0f}-{b:.0f}" for a, b in cores))
    tot = C.Counter(); boss = C.Counter(); p = C.defaultdict(C.Counter); spell = C.defaultdict(C.Counter); hits = C.defaultdict(C.Counter)
    for t, who, tgt, a, s in dmg:
        tot[who] += a; p[who][part(t, cores)] += a; spell[who][s] += a; hits[who][s] += 1
        if tgt == "Sentinel of Winter": boss[who] += a
    for w in sorted(tot, key=lambda w: -tot[w]) + ["party"]:
        if w == "party":
            for x in list(tot): tot[w] += tot[x]; boss[w] += boss[x]; p[w].update(p[x])
        print(f"   {w:7s} {tot[w]/1e6:6.1f}M {tot[w]/1e3/length:5.0f} k/s; boss {boss[w]/1e6:6.1f}M | " + " ".join(f"{k} {p[w][k]/1e3/max(sec[k],.1):5.0f}" for k in ("open", "cores", "after", "storm")) + f" k/s")
    return {w: {s: (spell[w][s] / length, hits[w][s] / length * 60) for s in spell[w]} for w in spell}
def ref(f):
    r = Run(f); own = {i: a.get("petOwner") for i, a in r.act.items()}
    dmg = []
    for e in r.ev:
        if e["dt"] != "DamageDoneF" or e["type"] != "damage" or not 0 <= r.t(e) <= r.len: continue
        s = e["sourceID"]; s = own.get(s) or s
        if s not in r.players or e.get("targetID") in r.players: continue
        dmg.append((r.t(e), CLS.get(r.n(s), r.n(s)), r.n(e["targetID"]), e.get("amount", 0) + e.get("absorbed", 0), e["abilityGameID"]))
    k = C.defaultdict(list)
    for e in r.ev:
        if e["dt"] in ("DamageDoneF", "CastsE") and (e.get("targetID") in r.core): k[(e["targetID"], e.get("targetInstance", 0))].append(r.t(e))
    cast = C.defaultdict(lambda: C.defaultdict(list))
    for e in r.ev:
        if e["dt"] == "CastsF" and e["type"] == "cast" and e["sourceID"] in r.players and 0 <= r.t(e) <= r.len: cast[CLS.get(r.n(e["sourceID"]), r.n(e["sourceID"]))][e["abilityGameID"]].append(r.t(e))
    return r.len, dmg, sorted((min(v), max(v)) for v in k.values()), cast
def ours(p):
    dmg = []; k = C.defaultdict(list); cast = C.defaultdict(lambda: C.defaultdict(list))
    for t, g, f, ty, x, y, d in p["ev"]:
        if f == "Combat.damage" and ty in ("done", "white", "pet_white") and 0 <= t <= p["len"] + .5:
            dmg.append((t, role(p, g), d.get("target"), d.get("amount") or 0, d.get("spell") or 1))
            if d.get("target") == "Fractured Shivercore": k[d["target_guid"]].append(t)
        elif f == "Combat.rotation" and ty == "cast_verified": cast[role(p, g)][d.get("spell")].append(t)
    return p["len"], dmg, sorted((min(v), max(v)) for v in k.values()), cast
if __name__ == "__main__":
    l, d, k, c = ref(sys.argv[1]); R = show("reference", l, d, k, c)
    ids = [int(x) for x in sys.argv[5].split(",")] if len(sys.argv) > 5 else None
    O = []
    for p in load(sys.argv[2], int(sys.argv[3]), sys.argv[4] if len(sys.argv) > 4 else "Sentinel of Winter", ("Combat.damage", "Combat.rotation"), ids):
        O.append(show(f"{p['tag']} {p['id']} {p['result']}", *ours(p)))
    names = {a["id"] if "id" in a else a.get("gameID"): a.get("name") for a in __import__("json").load(open(sys.argv[1]))["abilities"]}
    print("damage per second in thousands / hits a minute by spell: reference, then each pull")
    for w in ("Arms", "Outlaw", "Feral", "Brew", "Resto"):
        print("--", w); r = R.get(w, {}); allk = set(r)
        for o in O: allk |= set(o.get(w, {}))
        for s in sorted(allk, key=lambda s: -max([r.get(s, (0, 0))[0]] + [o.get(w, {}).get(s, (0, 0))[0] for o in O]))[:22]:
            print(f"   {s:8d} {str(names.get(s))[:24]:24s} {r.get(s,(0,0))[0]/1e3:6.1f}/{r.get(s,(0,0))[1]:4.0f} | " + " ".join(f"{o.get(w,{}).get(s,(0,0))[0]/1e3:6.1f}/{o.get(w,{}).get(s,(0,0))[1]:4.0f}" for o in O))
