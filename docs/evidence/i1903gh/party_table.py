#!/usr/bin/env python3
"""party_table.py DB LABEL:WAVE LETTER:ENC,.. ...: one line a first pull: length, result, first death (s, boss percent, who, the last enemy spell), Putrid Burst hits before it."""
import json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); nm = dict(c.execute("select guid,name from bot"))
S = {1234681: "Ravenous Bellow", 1235125: "Hearty Bellow", 1234734: "Spoiled Supplies", 1235129: "Bonespike Slam", 1235405: "Bonespiked", 1234846: "Toxic Spores", 1245593: "Putrid Burst"}
for arg in sys.argv[2:]:
    label, wave, ids = arg.split(":")
    print(label)
    for e in map(int, ids.split(",")):
        run, o, en, res = c.execute("select run_id,opened_ms,ended_ms,result from encounter where id=?", (e,)).fetchone()
        g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; q = ",".join(map(str, g))
        d = c.execute(f"select t,guid from event where run_id=? and feature='death' and type='died' and guid in ({q}) and t between ? and ? order by t limit 1", (run, o + 1000, en + 500)).fetchone()
        end = d[0] if d else en
        burst = c.execute(f"select count(*) from event where run_id=? and feature='damage' and type='taken' and guid in ({q}) and t between ? and ? and payload like '%\"spell\":1245593,%'", (run, o, end)).fetchone()[0]
        boss = [json.loads(p)["target_hp_pct"] if "target_hp_pct" in p else None for p, in c.execute(f"select payload from event where run_id=? and feature='damage' and type='done' and guid in ({q}) and t between ? and ? and payload like '%\"target_entry\":241812%' order by t desc limit 1", (run, end - 3000, end))]
        hit = c.execute("select payload from event where run_id=? and feature='damage' and type='taken' and guid=? and t<=? order by t desc limit 1", (run, d[1], d[0] + 30)).fetchone() if d else None
        sp = json.loads(hit[0])["spell"] if hit else 0
        print(f"  {wave}{nm[g[0]][-1]} encounter {e}: {res} after {(en - o) / 1000:.0f} s; first death {(end - o) / 1000:.0f} s, {nm[d[1]][:5] if d else '-'}, {S.get(sp, sp)}; Putrid Burst hits before it {burst}")
