"""Per hit after armor on the boss, normal and critical hits together: the reference player's `amount` (hitType 1 or 2 on
The Hoardmonger) against our bot's telemetry damage events in the encounter window. It holds what the DmgDone/DmgTaken
lines miss (the Ferocious Bite / Ravage energy multiplier, the rolling periodic carry); the critical share is printed for
both sides because it is not split out.
usage: hit_telemetry.py REF_HITS_JSON TELEMETRY_SQLITE ENCOUNTER_ID SUFFIX"""
import json, sqlite3, statistics as st, sys
ref_path, db_path, enc, sfx = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
d = json.load(open(ref_path))['events']
db = sqlite3.connect(db_path)
run, t0, t1 = db.execute("select run_id, opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
ROWS = ((1, 'Viadok', (100780, 205523, 121253, 450763, 450820, 1271011)), (2, 'Tuflashor', (441591, 22568, 5221, 1079, 155722)),
        (4, 'Tretrarreis', (12294, 7384, 281000, 262115)), (5, 'Saedragliax', (193315, 2098, 315341, 86392, 57841, 185763)))
for src, base, spells in ROWS:
    g = db.execute("select guid from bot where name=?", (base + sfx,)).fetchone()[0]
    crits = {s: (h, c) for s, h, c in db.execute("select spell, hits, crits from encounter_spell where encounter=? and guid=? and kind='damage'", (enc, g))}
    ev = [json.loads(p) for (p,) in db.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='done' and t between ? and ?", (run, g, t0, t1))]
    for s in spells:
        ref = [e for e in d if e['sourceID'] == src and e['abilityGameID'] == s and e['targetID'] == 28 and e.get('hitType') in (1, 2)]
        ours = [e['amount'] for e in ev if e.get('spell') == s and e.get('target_entry') == 241812]
        if not ref or not ours:
            continue
        rc = sum(1 for e in ref if e['hitType'] == 2) / len(ref)
        h, c = crits.get(s, (0, 0))
        r = st.median(e['amount'] for e in ref)
        print(f"{base + sfx:14} {s:>8} ref n {len(ref):3} med {r:9,.0f} crit {rc:4.2f} | ours n {len(ours):3} med {st.median(ours):9,.0f} crit {c / h if h else 0:4.2f} | ratio {st.median(ours) / r:4.2f}")
