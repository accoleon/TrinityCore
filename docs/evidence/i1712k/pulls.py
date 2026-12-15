import sqlite3,sys
f=sys.argv[1]; db=sqlite3.connect(f'file:{f}?immutable=1',uri=True)
print('enc  side    kill_s  raid_k/s  vs_vNkX  arms_k/s  ret_k/s(mean of 4)  ret_each  deaths')
for e,side in [(1,'before'),(2,'before'),(3,'before'),(4,'arms'),(5,'arms'),(6,'arms'),(7,'after'),(8,'after'),(9,'after')]:
    dur=db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?',(e,)).fetchone()[0]
    raid=db.execute("select sum(amount) from encounter_spell where encounter=? and kind='damage'",(e,)).fetchone()[0]/dur/1000
    def spec(sp):
        return [db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage'",(e,g)).fetchone()[0]/dur/1000 for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=?',(e,sp))]
    a=spec(71); r=spec(70); d=db.execute('select count(*) from encounter_death where encounter=?',(e,)).fetchone()[0]
    print(f"{e:3}  {side:7} {dur:6.1f}  {raid:8.1f}  {raid/3418.1:6.2f}  {a[0]:8.1f}  {sum(r)/len(r):8.1f}  {' '.join(f'{x:.0f}' for x in sorted(r,reverse=True))}  {d}")
