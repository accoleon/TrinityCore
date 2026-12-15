import sqlite3, sys, re, json, collections
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
log = [l for f in [sys.argv[2]] + sys.argv[4:] for l in open(f).read().splitlines()]
ref = json.load(open(sys.argv[3]))
encs = db.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where encounter_id=3421 order by id").fetchall()
names = {g: n for g, n in db.execute("select guid,name from bot")}
inst2enc = {}
for e in encs: inst2enc[e[1]] = e[0]
casts = collections.defaultdict(list)
for l in log:
    m = re.search(r"\[3421 t=([\d.]+)s i(\d+)\] (\w+) \(\d+\) casts \d+ (Clotted Bolt|Concentrated Spittle) on (\w+)", l)
    if m and int(m[2]) in inst2enc: casts[inst2enc[int(m[2])]].append(f"{m[1]}s {m[4]}->{m[5]}")
ref_dmg = ref['damage_done']['amount']; ref_dur = ref['duration_s']
tanks = ('Dalith', 'Vlaetheik', 'Rilaglou', 'Haethal')
for eid, inst, o, e, res in encs:
    dur = (e - o) / 1000
    dmg = db.execute("select sum(amount) from encounter_spell where encounter=? and kind='damage'", (eid,)).fetchone()[0] or 0
    deaths = db.execute("select count(*) from encounter_death where encounter=?", (eid,)).fetchone()[0]
    print(f"== pull {eid} (instance {inst}) {res} {dur:.1f}s  raid damage {dmg/1e6:.1f}M ({dmg/dur/1000:.0f}k/s; vNkX {ref_dmg/ref_dur/1000:.0f}k/s, ratio {dmg/dur/(ref_dmg/ref_dur):.2f})  deaths {deaths}")
    print(f"   Clotted Bolt/Spittle casts: {len(casts[eid])}  {'; '.join(casts[eid])}")
    rows = db.execute("""select b.name, s.source_entry, sum(s.amount), sum(s.absorbed), sum(s.hits) from encounter_spell s join bot b on b.guid=s.guid
        where s.encounter=? and s.kind='taken' and s.source_entry in (257361,257368) and s.spell=0 group by b.name, s.source_entry""", (eid,)).fetchall()
    for n, src, amt, ab, hits in rows:
        if n.rstrip('bcdefghijklm').rstrip() and any(n.startswith(t) for t in tanks):
            print(f"   boss melee {('Vexhul' if src==257361 else 'Ithraz'):6} -> {n:12} {amt/1e6:6.2f}M taken (+{ab/1e6:.2f}M absorbed) over {hits} landed")
    au = db.execute("""select b.name, a.spell, sum(a.uptime_ms) from encounter_aura a join bot b on b.guid=a.guid where a.encounter=? and a.self=1
        and a.spell in (190456,132404,192081,22812,22842) group by b.name,a.spell""", (eid,)).fetchall()
    lab = {190456: 'Ignore Pain', 132404: 'Shield Block', 192081: 'Ironfur', 22812: 'Barkskin', 22842: 'Frenzied Regeneration'}
    for n, sp, up in au:
        if any(n.startswith(t) for t in tanks):
            print(f"   uptime {n:12} {lab[sp]:22} {100*up/(e-o):5.1f}%")
    for n in [r[0] for r in db.execute("select distinct b.name from encounter_player p join bot b on b.guid=p.guid where p.encounter=?", (eid,))]:
        if any(n.startswith(t) for t in ('Dalith', 'Vlaetheik', 'Rilaglou')):
            fr = db.execute("select coalesce(sum(a.applications),0) from encounter_aura a join bot b on b.guid=a.guid where a.encounter=? and b.name=? and a.spell=22842 and a.self=1", (eid, n)).fetchone()[0]
            if n.startswith(('Vlaetheik', 'Rilaglou')):
                print(f"   casts  {n:12} Frenzied Regeneration {fr}")
            tot = db.execute("select sum(s.amount) from encounter_spell s join bot b on b.guid=s.guid where s.encounter=? and b.name=? and s.kind='damage'", (eid, n)).fetchone()[0] or 0
            print(f"   damage {n:12} {tot/1e6:6.2f}M  {tot/dur/1000:6.1f}k/s")
