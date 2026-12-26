"""draw.py FILE.sqlite [label...]: the draw of the second gather: what woke each creature (second, entry, spawn, how, by whom, yards) and the puller's pull rows from 35 s before the first effigy to 6 s after."""
from hunger import *
db=sys.argv[1]
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True);cols=['t','unit','how','enemy','owner','enemy_yd','notice_yd','caller','x','y']
for K in keys(db):
    if sys.argv[2:] and K['label'].split()[1] not in sys.argv[2:]: continue
    E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2];e=E[0];S=K['start'];a,b=e[0]-35,e[0]+4;tk=next(g for g in K['members'] if K['members'][g][2]=='tank')
    print('==',K['label'],'effigy',round(e[0],1),'lived',round(e[2]-e[0],1));out=[]
    for r in c.execute('select b.begin_ms,b.unit,w.how,w.enemy,w.owner,round(w.enemy_yd),round(w.notice_yd),w.caller,round(b.begin_x),round(b.begin_y) from creature_combat b left join creature_woken w on w.combat=b.id where b.run_id=? and b.instance_id=? and b.begin_ms between ? and ? order by b.begin_ms',(K['run'],K['instance'],S+a*1000,S+b*1000)):
        d=dict(zip(cols,r));t=(d.pop('t')-S)/1000;u=K['unit'].get(d.get('unit'),('?','?'));d['enemy']=SP.get(K['members'].get(K['unit'].get(d['enemy'],(0,0))[1],(0,0))[1],K['unit'].get(d['enemy'],(0,0))[1]);d['caller']=K['unit'].get(d['caller'],(0,None))[1];p=near(K,tk,t)
        out.append((t,f"WOKEN {u[1]} {u[0]} tank at ({p[1]:.0f},{p[2]:.0f}) "+' '.join(f'{k}={v}' for k,v in d.items() if k not in('id','run_id','instance_id') and v is not None)))
    for t,g,f,ty,d in K['ev']:
        if a<=t<=b and f=='pull' and ty not in('stand_pack','stand_reason'): out.append((t,f"{ty} "+' '.join(f'{k}={v}' for k,v in d.items() if k not in('group','instance_id') and v not in('',None))[:300]))
    for t,s in sorted(out): print(f'  {t:.1f} {s}')
