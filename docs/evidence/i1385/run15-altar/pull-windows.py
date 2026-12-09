"""Per-20 s windows of one encounter from an event store: pull-windows.py <bots-events.sqlite> <encounter id>.
Raid damage (Combat.damage.done amounts) per target entry, bots dealing damage, and the Bloodlust-family casts."""
import collections, json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); enc = int(sys.argv[2])
o, e, name = db.execute("select opened_ms, ended_ms, name from encounter where id=?", (enc,)).fetchone()
W = 20000; win = collections.defaultdict(lambda: dict(amt=collections.Counter(), bots=set()))
for t, guid, p in db.execute("select t, guid, payload from event where subsystem='Combat' and feature='damage' and type='done' and t between ? and ?", (o, e)):
    d = json.loads(p); k = (t - o) // W
    win[k]["amt"][d.get("target_entry")] += d.get("amount", 0); win[k]["bots"].add(guid)
print(f"encounter {enc} {name} {(e - o) / 1000:.1f} s; window|raid damage M|bots dealing damage|top targets (entry: M)")
for k in sorted(win):
    w = win[k]
    print(f'{k * 20:4d}|{sum(w["amt"].values()) / 1e6:5.1f}|{len(w["bots"]):2d}|', {en: round(v / 1e6, 1) for en, v in w["amt"].most_common(3)})
names = dict(db.execute("select guid, name from encounter_player where encounter=?", (enc,)).fetchall())
print("Bloodlust-family casts (cast_verified): t_s|bot|spell")
for t, guid, sp in db.execute("select t, guid, json_extract(payload,'$.spell') from event where subsystem='Combat' and feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell') in (2825,32182,80353,390386) and t between ? and ? order by t", (o - 5000, e)):
    print(f"{(t - o) / 1000:6.1f}|{names.get(guid, guid)}|{sp}")
