#!/usr/bin/env python3
"""Per pull: kill time, raid damage per second against vNkXcCVTYx2p8BZD#1, deaths, the Feral's k/s and active %.
usage: pulls.py <sqlite> <reference json> <wave>=<id,id,id> [...]"""
import json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
ref = json.load(open(sys.argv[2]))
ref_kps = ref["damage_done"]["amount"] / ref["duration_s"] / 1000
print(f"reference {ref['report']}#{ref['fight']}: {ref['duration_s']:.1f} s, raid {ref_kps:.1f} k/s")
print("wave     enc  kill_s  raid_k/s  vs_ref  deaths  feral  feral_k/s  feral_active%")
for w in sys.argv[3:]:
    wave, ids = w.split("=")
    ferals = []
    for enc in map(int, ids.split(",")):
        o, e, result = db.execute("select opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
        dur = (e - o) / 1000
        raid = db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and kind='damage'", (enc,)).fetchone()[0]
        deaths = db.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (enc,)).fetchone()[0]
        name, guid, active = db.execute("select name, guid, active_ms from encounter_player where encounter=? and spec=103", (enc,)).fetchone()
        fd = db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage'", (enc, guid)).fetchone()[0]
        ferals.append(fd / dur / 1000)
        print(f"{wave:8s} {enc:3d}  {dur:6.1f}  {raid/dur/1000:8.1f}  {raid/dur/1000/ref_kps:6.2f}  {deaths:6d}  {name:9s} {fd/dur/1000:8.1f}  {active/(e-o)*100:6.1f}")
    print(f"{wave:8s} Feral k/s pooled median {statistics.median(ferals):.1f}, worst {min(ferals):.1f}")
