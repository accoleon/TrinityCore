"""Per encounter and bot: Surging Totem casts, Tremor 455622 hits grouped per totem (by the cast time), targets per Tremor,
and Sunderings; from the slice's bots-events.sqlite. args: sqlite enc:bot ..."""
import sqlite3, sys, json, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for arg in sys.argv[2:]:
    enc, bot = arg.split(':')
    o, e = db.execute('select opened_ms, ended_ms from encounter where id=?', (int(enc),)).fetchone()
    guid = db.execute("select guid from encounter_player where encounter=? and name=?", (int(enc), bot)).fetchone()[0]
    rows = db.execute("select e.t, e.type, e.feature, payload from event e where e.guid=? and e.t between ? and ? "
                      "and ((e.feature='damage' and e.type='done') or (e.feature='rotation' and e.type in ('cast_verified','cast_unverified'))) order by e.t",
                      (guid, o, e)).fetchall()
    totems = [t for t, ty, f, p in rows if f == 'rotation' and json.loads(p).get('spell') == 444995]
    sund = [t for t, ty, f, p in rows if f == 'rotation' and json.loads(p).get('spell') == 197214]
    tremors = [(t, json.loads(p)['target_guid']) for t, ty, f, p in rows if f == 'damage' and json.loads(p).get('spell') == 455622]
    by_t = collections.OrderedDict()
    for t, g in tremors:
        by_t.setdefault(t // 150, []).append(g)
    dur = (e - o) / 1000
    print(f"encounter {enc} {bot} ({dur:.0f} s): Surging Totem casts at {[round((t-o)/1000,1) for t in totems]}, Sundering {len(sund)}, "
          f"Tremor hits {len(tremors)} ({len(tremors)/dur*60:.1f}/min), Tremor events {len(by_t)}, targets per event {collections.Counter(len(v) for v in by_t.values())}")
    for i, tt in enumerate(totems):
        end = tt + 25000
        ev = [k for k in by_t if tt <= k * 150 < end + 150]
        print(f"  totem {i+1} at {(tt-o)/1000:.1f} s: {len(ev)} Tremor events in its 25 s at {[round((k*150-o)/1000,1) for k in ev]}")
