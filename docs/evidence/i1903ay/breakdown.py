"""Damage per second by ability on The Hoardmonger, ours (pooled over encounters, encounter_spell) against the reference
player's (DamageDone events on the boss, targetID 28, 236.4 s window): dps, hits per minute, mean per hit, critical share.
usage: breakdown.py REF_HITS_JSON TELEMETRY_SQLITE ENC[,ENC...] SPEC"""
import json, sqlite3, sys, collections
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
T = wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS")
nm = lambda s: (T.by_id.get(s) or {'Name': '?'})['Name']
SRC = {268: 1, 103: 2, 264: 3, 71: 4, 260: 5}
d = json.load(open(sys.argv[1]))
win = (d['window'][1] - d['window'][0]) / 1000 if isinstance(d['window'], list) else 236.4
db = sqlite3.connect(sys.argv[2]); encs = [int(e) for e in sys.argv[3].split(',')]; spec = int(sys.argv[4])
src = SRC[spec]
pets = {a['id'] for a in d['actors'] if a.get('petOwner') == src} if isinstance(d['actors'], list) else set()
ref = collections.defaultdict(lambda: [0, 0, 0])
for e in d['events']:
    if (e['sourceID'] == src or e['sourceID'] in pets) and e['targetID'] == 28 and e.get('hitType') in (1, 2):
        r = ref[e['abilityGameID']]; r[0] += e['amount'] + e.get('absorbed', 0); r[1] += 1; r[2] += e['hitType'] == 2
ours = collections.defaultdict(lambda: [0, 0, 0]); dur = 0
for enc in encs:
    t0, t1 = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone(); dur += (t1 - t0) / 1000
    g = db.execute("select guid from encounter_player where encounter=? and spec=?", (enc, spec)).fetchone()[0]
    for s, a, ab, h, c in db.execute("select spell, amount, absorbed, hits, crits from encounter_spell where encounter=? and guid=? and kind='damage'", (enc, g)):
        o = ours[s]; o[0] += a + ab; o[1] += h; o[2] += c
rt = sum(v[0] for v in ref.values()) / win; ot = sum(v[0] for v in ours.values()) / dur
print(f"spec {spec}: ref {rt:,.0f} dps over {win:.1f} s | ours {ot:,.0f} dps over {dur:.1f} s (encounters {sys.argv[3]})")
print(f"{'spell':>8} {'name':22} {'ref dps':>9} {'/min':>5} {'per hit':>8} {'crit':>4} | {'ours dps':>9} {'/min':>5} {'per hit':>8} {'crit':>4} | dps ratio")
for s in sorted(set(ref) | set(ours), key=lambda s: -(ref[s][0] / win + ours[s][0] / dur))[:22]:
    r, o = ref[s], ours[s]
    f = lambda v, w: f"{v[0] / w:9,.0f} {v[1] / w * 60:5.1f} {v[0] / v[1] if v[1] else 0:8,.0f} {v[2] / v[1] if v[1] else 0:4.2f}"
    print(f"{s:>8} {nm(s)[:22]:22} {f(r, win)} | {f(o, dur)} | {(o[0] / dur) / (r[0] / win) if r[0] else float('inf'):5.2f}")
