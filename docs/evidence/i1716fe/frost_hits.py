import sqlite3, sys, json, statistics as st
db, enc = sys.argv[1], int(sys.argv[2]); who = sys.argv[3] if len(sys.argv) > 3 else 'Flodimc'
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
o, e, res = c.execute("select opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
dur = (e - o) / 1000
print(f"encounter {enc} {res} {dur:.1f} s  player {who}")
rows = c.execute("select t, payload from event where type='spellhit' and t between ? and ? and json_extract(payload,'$.caster')=?", (o, e, who)).fetchall()
hits = {}
for t, p in rows:
    d = json.loads(p)
    if d['kind'] != 'dmg': continue
    hits.setdefault(d['spell'], []).append(d)
ref = {325461: (4500, 25651, 39/43), 1264084: (10621, 33431, 38/43), 441424: (42067, 78799, 3/12), 441426: (16812, 33625, 6/12)}
tot = sum(d['amount'] + d['absorbed'] for v in hits.values() for d in v)
for sp in (325461, 1264084, 441424, 441426):
    v = hits.get(sp, [])
    cr = [d['amount'] + d['absorbed'] for d in v if d['crit']]; nc = [d['amount'] + d['absorbed'] for d in v if not d['crit']]
    r = ref[sp]
    f = lambda xs: st.mean(xs) if xs else 0
    print(f"{sp}: hits {len(v)} crit {len(cr)} ({len(cr)/max(1,len(v)):.2f}, ref {r[2]:.2f})  noncrit {f(nc):.0f} ({f(nc)/r[0]:.2f})  crit {f(cr):.0f} ({f(cr)/r[1]:.2f})")
for sp, nm in ((51124, 'Killing Machine'), (47568, 'Empower Rune Weapon buff?'), (1230959, 'ERW buff'), (51271, 'Pillar of Frost'), (59052, 'Rime'), (207256, 'Obliteration aura'), (441416, 'Exterminate buff')):
    for a in c.execute("select applications, refreshes, uptime_ms from encounter_aura a join bot b on 1=0 where 0", ()):
        pass
g = c.execute("select guid from event where json_extract(payload,'$.caster')=? limit 1", (who,)).fetchone()[0]
for sp, nm in ((51124, 'Killing Machine'), (1230959, 'ERW buff'), (51271, 'Pillar of Frost'), (59052, 'Rime'), (207256, 'Obliteration aura'), (441416, 'Exterminate buff')):
    r = c.execute("select sum(applications), sum(refreshes), sum(uptime_ms) from encounter_aura where encounter=? and guid=? and spell=?", (enc, g, sp)).fetchone()
    print(f"aura {sp} {nm}: applications {r[0]} refreshes {r[1]} uptime {(r[2] or 0)/1000:.0f} s  per min {(r[0] or 0)/dur*60:.1f}")
for sp in (47568, 51271, 49020, 49184, 49143, 439843):
    r = c.execute("select kind, hits, crits, amount from encounter_spell where encounter=? and guid=? and spell=?", (enc, g, sp)).fetchall()
    print("spell", sp, r)
print(f"total damage rows {tot} dps {tot/dur:.0f}")
