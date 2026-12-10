"""Elemental Blast in a pull: landed casts (rotation face_hold_end outcome landed, spell 117014), 117014 and Overload
120588 hits of the bot's own damage, per landed cast. usage: python3 -I pulleb.py <bots-events.sqlite> <encounter id>..."""
import collections, json, sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
for enc in map(int, sys.argv[2:]):
    t0, t1 = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (enc,)).fetchone()
    for (n,) in db.execute("SELECT name FROM encounter_player WHERE encounter=? AND name LIKE 'Argyll%'", (enc,)):
        landed, hits = 0, collections.Counter()
        for f, ty, p in db.execute('SELECT e.feature, e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND e.t BETWEEN ? AND ?', (n, t0, t1)):
            q = json.loads(p)
            if f == 'rotation' and ty == 'cast' and q.get('what') == 'face_hold_end' and q.get('outcome') == 'landed' and q.get('spell') == 117014: landed += 1
            if f == 'metrics' and ty == 'spellhit' and q.get('caster') == n and q.get('kind') == 'dmg': hits[q['spell']] += 1
        print('encounter %d %s: Elemental Blast landed casts %d, 117014 hits %d, 120588 hits %d -> %.2f hits per cast (117014 %.2f, Overload %.2f)' % (
            enc, n, landed, hits[117014], hits[120588], (hits[117014] + hits[120588]) / max(1, landed), hits[117014] / max(1, landed), hits[120588] / max(1, landed)))
