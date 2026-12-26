# The checks of this set on one archive: the stand, its place, who is beside the tank there, damage and deaths. Seconds on the key's timer.
from track import *
ST=[];FAR=[];D=[];alive=oth=0;P8=[]
for n,(inst,st,m) in enumerate(K,1):
    q=','.join(map(str,m.values()))
    s=(d.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' order by t",(rn,inst)).fetchone()[0]-st)/1e3
    o=key(n,inst,st,m,12,62,False)
    at8=next((k for k in o if o[k][2]>=10),None)
    # members at the stand itself, by the samples next to it
    pos={a:min(((abs(t-st-s*1000),x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?',(rn,g,st+s*1000-1500,st+s*1000+1500))),default=None) for a,g in m.items()}
    T=pos['Brew']; far={a:round(math.dist(T[1:],p[1:])) for a,p in pos.items() if a!='Brew' and p}
    dmg=(d.execute(f'select sum(amount) from damage_done where run_id=? and guid in({q}) and t>=? and t<?',(rn,st,st+100000)).fetchone()[0] or 0)/1e6
    dead=sorted((round((t-st)/1e3,1),a) for a,g in m.items() for t, in d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t>?',(rn,g,st)) if t and t<st+130000)
    tk=next((t for t,a in dead if a=='Brew'),None); ot=[x for x in dead if x[1]!='Brew']; alive+=tk is None; oth+=not ot
    tkd=(d.execute('select sum(health_removed) from damage_taken where run_id=? and guid=? and t between ? and ?',(rn,m['Brew'],st+12000,st+s*1000)).fetchone()[0] or 0)/1e6
    ST.append(s);FAR.append(max(far.values()));D.append(dmg);P8.append(at8 or 99)
    near=o[round(s)][2] if round(s) in o else None
    print(f'{n:2} stood {s:.1f} at ({T[1]:.0f},{T[2]:.0f}), within 8 yd then {near}, 10 near at {at8} | from the tank {far} | walked 12-40 s {sum(o[k][1] for k in o if 12<=k<=40):.0f} yd, tank lost {tkd:.1f}M before the stand | to 100 s {dmg:.0f}M | tank {tk or "alive"} others {ot}')
N=len(K)
print(f'keys {N}: stand median {S.median(ST):.1f} (41), spread {max(ST)-min(ST):.1f} (6); 10 within 8 yd at median {S.median(P8):.0f}, spread {max(P8)-min(P8)}; all within 30 yd in {sum(f<=30 for f in FAR)} (12); damage to 100 s median {S.median(D):.0f}M mean {S.mean(D):.0f}M (212); tank alive at 130 s {alive} (10); nobody else dead {oth} (9)')
