import sqlite3,sys
# usage: pulls.py <bots-events.sqlite> side=enc,enc ...
f=sys.argv[1]; db=sqlite3.connect(f'file:{f}?immutable=1',uri=True)
sides=[(s.split('=')[0],[int(x) for x in s.split('=')[1].split(',')]) for s in sys.argv[2:]]
print('enc  side    kill_s  raid_k/s  vs_vNkX  demo_k/s(each)      feral_k/s(mean) feral_each              deaths')
for side,encs in sides:
    for e in encs:
        dur=db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?',(e,)).fetchone()[0]
        raid=db.execute("select sum(amount) from encounter_spell where encounter=? and kind='damage'",(e,)).fetchone()[0]/dur/1000
        def spec(sp):
            return [db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage'",(e,g)).fetchone()[0]/dur/1000 for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=?',(e,sp))]
        a=spec(266); r=spec(103); d=db.execute('select count(*) from encounter_death where encounter=?',(e,)).fetchone()[0]
        print(f"{e:3}  {side:7} {dur:6.1f}  {raid:8.1f}  {raid/3418.1:6.2f}  {' '.join(f'{x:.0f}' for x in a):18}  {(sum(r)/len(r) if r else 0):8.1f}  {' '.join(f'{x:.0f}' for x in sorted(r,reverse=True)):24} {d}")
