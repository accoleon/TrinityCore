import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24")
import wcl
T0, T1 = float(sys.argv[1]), float(sys.argv[2])
W = (int(wcl.FIGHT_START + T0*1000), int(wcl.FIGHT_START + T1*1000))
c, _ = wcl.events("Casts", "Friendlies", W, extra_ok=True)
h, _ = wcl.events("Healing", "Friendlies", W, extra_ok=True)
ev = [(e["timestamp"], "spawn"+str(e["abilityGameID"])[-1], e.get("x"), e.get("y")) for e in c if e.get("sourceID") == 1 and e.get("abilityGameID") in (124506, 124503) and e["type"] == "cast"]
ev += [(e["timestamp"], "HEAL", e.get("amount",0)+e.get("overheal",0), e.get("hitType")) for e in h if e.get("sourceID") == 1 and e.get("targetID") == 1 and e.get("abilityGameID") in (124507, 178173)]
ev.sort()
for t, k, a, b in ev: print(f"{(t - wcl.FIGHT_START)/1000:7.2f} {k} {a} {b}")
