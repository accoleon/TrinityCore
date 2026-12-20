"""hit_telemetry.py pooled over several encounters: per hit after armor on the boss (ours over every listed encounter
against the reference's), the critical share from the hits themselves (encounter_spell crits over hits, summed).
usage: pooled_hits.py REF_HITS_JSON TELEMETRY_SQLITE ENC[,ENC...]"""
import json, sqlite3, statistics as st, sys
d = json.load(open(sys.argv[1]))['events']
db = sqlite3.connect(sys.argv[2])
encs = [int(e) for e in sys.argv[3].split(',')]
SPECS = {268: (1, (100780, 205523, 121253, 450763, 1271011)), 103: (2, (441591, 22568, 5221, 1079, 155722)),
         71: (4, (12294, 7384, 1464, 260798, 262115)), 260: (5, (193315, 2098, 315341, 86392, 57841, 185763))}
for spec, (src, spells) in SPECS.items():
    for s in spells:
        ours, hits, crits = [], 0, 0
        for enc in encs:
            run, t0, t1 = db.execute("select run_id, opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
            g = db.execute("select guid from encounter_player where encounter=? and spec=?", (enc, spec)).fetchone()[0]
            for (p,) in db.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='done' and t between ? and ?", (run, g, t0, t1)):
                e = json.loads(p)
                if e.get('spell') == s and e.get('target_entry') == 241812:
                    ours.append(e['amount'])
            r = db.execute("select hits, crits from encounter_spell where encounter=? and guid=? and spell=? and kind='damage'", (enc, g, s)).fetchone()
            if r:
                hits += r[0]; crits += r[1]
        ref = [e for e in d if e['sourceID'] == src and e['abilityGameID'] == s and e['targetID'] == 28 and e.get('hitType') in (1, 2)]
        if not ref or not ours:
            continue
        rc = sum(1 for e in ref if e['hitType'] == 2) / len(ref)
        r = st.median(e['amount'] for e in ref)
        print(f"spec {spec:3} {s:>8} ref n {len(ref):3} med {r:9,.0f} crit {rc:4.2f} | ours n {len(ours):3} med {st.median(ours):9,.0f} crit {crits / hits if hits else 0:4.2f} | ratio {st.median(ours) / r:4.2f}")
