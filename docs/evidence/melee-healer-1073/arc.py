import sqlite3, json, sys
db = sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/slice-i1073/logs/worldserver/bots-events.sqlite?mode=ro', uri=True)
for label, start in (a.split('=') for a in sys.argv[1:]):
    s = int(start)
    for bot in ('Lumira', 'Jayson'):
        rows = [(t, json.loads(p)) for t, p in db.execute(
            "SELECT e.t, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND e.t>=? AND e.t<? AND e.type='posture'",
            (bot, s + 40000, s + 82000))]
        melee = [(t, p) for t, p in rows if p.get('what') == 'melee']
        geo = [(t, p) for t, p in rows if p.get('what') == 'geometry']
        picks = [t for t, p in rows if p.get('what') in ('healer_spot', 'healer_spot_none', 'take_spot_behind')]
        front = [(t, p) for t, p in melee if p.get('off_facing_deg', 180) < 60]
        why = []
        for t, p in front:
            g = next((gp for gt, gp in geo if gt == t), {})
            victim_me = g.get('victim') == bot
            repick = any(abs(pt - t) <= 2000 for pt in picks)
            why.append(f"{p['off_facing_deg']:.0f}deg {'on_healer' if victim_me else 'victim=' + str(g.get('victim'))}{' repick' if repick else ' held'}")
        spots = [p for t, p in rows if p.get('what') == 'healer_spot']
        nones = sum(1 for t, p in rows if p.get('what') == 'healer_spot_none')
        print(f"{label} {bot}: melee readings {len(melee)}, front-arc {len(front)} ({(len(front)/len(melee)*100 if melee else 0):.0f}%), healer_spot {len(spots)} none {nones}, max dist {max((p['distance'] for t,p in melee), default=0):.1f}; " + '; '.join(why))
