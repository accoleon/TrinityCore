"""Who hits Zul'jan in The Coiled Altar's Intermission, and when each bot starts:
intermission-attackers.py <bots-events.sqlite> <encounter id> <Intermission start s> [length s, 38]."""
import collections, json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); enc = int(sys.argv[2])
o, = db.execute("select opened_ms from encounter where id=?", (enc,)).fetchone()
a = o + int(float(sys.argv[3]) * 1000); b = a + int(float(sys.argv[4] if len(sys.argv) > 4 else 38) * 1000)
names = dict(db.execute("select guid, name from encounter_player where encounter=?", (enc,)).fetchall())
first, amt, per5, other = {}, collections.Counter(), collections.Counter(), collections.Counter()
for t, g, p in db.execute("select t, guid, payload from event where subsystem='Combat' and feature='damage' and type='done' and t between ? and ?", (a, b)):
    d = json.loads(p)
    if d.get("target_entry") != 257911:
        other[d.get("target_entry")] += d.get("amount", 0); continue
    first.setdefault(g, (t - a) / 1000); amt[g] += d.get("amount", 0); per5[int((t - a) / 5000)] += d.get("amount", 0)
print(f"encounter {enc}: Zul'jan damage per 5 s of the Intermission (M):", {k * 5: round(v / 1e6, 1) for k, v in sorted(per5.items())})
print("damage to other targets (entry: M):", {k: round(v / 1e6, 2) for k, v in other.items()})
print(f"{len(amt)} of {len(names)} players hit Zul'jan; bot|first hit s after the Intermission start|M")
for g, v in sorted(amt.items(), key=lambda x: -x[1]):
    print(f"{names.get(g, g)}|{first[g]:.1f}|{v / 1e6:.1f}")
