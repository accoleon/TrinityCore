"""joins.py DB [SPAWNX SPAWNY]: every fight of the patrolling Spirit of Hunger 11000565 to second 420: how it began (`creature_woken`), its enemy, the caller, the first blows on it, the tank's place and the five members' yards
to it, the drawn creatures' yards; then the deaths of each key."""
import sqlite3,sys,math,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
SP={62:'Arcane',65:'HolyPal',71:'Arms',104:'Guardian',250:'BloodDK',261:'Subtlety',262:'Elemental',264:'RestoSh',266:'Demo',268:'Brew'}
for k,run,inst,st,route in c.execute('select id,run_id,instance_id,started_ms,route from keystone_run').fetchall():
    M={g:(n[-2:],SP.get(s,s),r) for g,n,s,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
    nm=next(iter(M.values()))[0]
    for cid,u,b,e,by,x,y in c.execute("select cc.id,unit,begin_ms,end_ms,end_by,begin_x,begin_y from creature_combat cc join unit u on u.id=unit where run_id=? and instance_id=? and entry=245855 and begin_x>4145 and begin_x<4210 and begin_y<-5060 and begin_ms<? order by begin_ms",(run,inst,st+420000)).fetchall():
        w=c.execute("select how,(select name from unit where id=enemy),enemy_yd,notice_yd,(select name||' '||entry from unit where id=caller) from creature_woken where combat=?",(cid,)).fetchone()
        h=[(t-b,M.get(g,('?','?'))[1],sp) for t,g,sp in c.execute('select t,guid,spell from damage_done where run_id=? and target=? and t between ? and ? order by t limit 4',(run,u,b-300,b+1500))]
        near=sorted((round(math.dist((x,y),(p[0]/100,p[1]/100))),v[1],(p[0]//100-4100,p[1]//100+5100)) for g,v in M.items() for p in [c.execute('select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(run,g,b-1500,b+1500,b)).fetchone()] if p)
        cr=sorted((round(math.dist((x,y),(p[0]/100,p[1]/100))),n) for v,n in c.execute('select unit,name from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and begin_ms<? and (end_ms is null or end_ms>?) and max_hp>2000000',(run,inst,b-50,b)).fetchall() for p in [c.execute('select x,y from creature_sample where run_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1',(run,v,b-1500,b+1500,b)).fetchone()] if p)
        print(nm,route[-8:],f'{(b-st)/1000:.1f}',(round(x-4100),round(y+5100)),'for',e and round((e-b)/1000),by,'| woken',w,'| blows',h,'| members',near,'| pack',cr[:4])
    D=[(round((t-st)/1000,1),M[g][1],(c.execute('select name from unit where id=?',(s,)).fetchone() or ('?',))[0],sp) for t,g,s,sp in c.execute(f"select t,guid,source,spell from damage_taken where run_id=? and killed=1 and guid in ({','.join(map(str,M))}) and t between ? and ? order by t",(run,st,st+420000))]
    if D: print(nm,route[-8:],'deaths',D)
