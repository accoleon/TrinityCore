"""Ours: hits (with absorbs), health lost and own healing of the tank a creature-second of the gather, from entry in combat to the stand, over the time after it (10 s, and until 80 % are dead)."""
import pickle,json,sqlite3
from collections import defaultdict
exec(open('engaged.py').read().split('R=defaultdict')[0].split('"""',2)[2])
tk={v[-2:]:u for u,v in nm.items() if v.startswith('Kedrel')}
Z=defaultdict(lambda:[0]*8)
for g in G:
    fam=[u for u,v in nm.items() if v[-2:]==g['id']]
    b=g['stand']; d2={}
    for u in fam:
        for t,p in c.execute("select t,payload from event where run_id=2 and guid=? and t between ? and ? and feature='damage' and type='done' and payload like '%\"killed\":true%'",(u,int(g['contact']*1000),int(b*1000+90000))): d2[json.loads(p)['target_guid']]=t/1000
    ent={k:min(E[g['id']].get(k,(t1,))[0],t1) for k,t1 in g['first'].items()}
    ent={k:max(v,g['first'][k]-10) for k,v in ent.items()}
    dd=sorted(d2.get(k,b+90) for k in ent); end=min(b+90,dd[int(len(dd)*.8)-1] if dd else b+90)
    if end<b+10: end=b+10
    a=min(ent.values())
    rows=[]
    for t,p in c.execute("select t,payload from event where run_id=2 and guid=? and t between ? and ? and feature='damage' and type='taken'",(tk[g['id']],int(a*1000),int(end*1000))):
        d=json.loads(p)
        if d.get('source_guid') in ent: rows.append((t/1000,d.get('damage',0),d.get('absorbed',0),ent[d['source_guid']]))
    w=lambda x,y:sum(max(0,min(y,d2.get(k,1e18))-max(x,v)) for k,v in ent.items())
    for key in('all',g['lv']):
        z=Z[key]
        z[0]+=sum(r[1]+r[2] for r in rows if r[0]<b); z[1]+=sum(r[1] for r in rows if r[0]<b); z[2]+=w(a,b)
        z[3]+=sum(r[1]+r[2] for r in rows if b<=r[0]<b+10); z[4]+=sum(r[1] for r in rows if b<=r[0]<b+10); z[5]+=w(b,b+10)
        z[6]+=sum(r[1]+r[2] for r in rows if b<=r[0]<end); z[7]+=w(b,end)
        g.setdefault('late',[0,0]); 
    L=Z['late']; L[0]+=sum(r[1] for r in rows if b<=r[0]<end)
for k,z in Z.items():
    if k!='late': print(k,'k a creature-s: draw %.1f, 10 s of the stand %.1f, to the end %.1f | share of hits %.2f (to the end %.2f), of health lost %.2f | creature-s draw %d after %d'%(z[0]/z[2]/1e3,z[3]/z[5]/1e3,z[6]/z[7]/1e3,z[0]/z[2]/(z[3]/z[5]),z[0]/z[2]/(z[6]/z[7]),z[1]/z[2]/(z[4]/z[5]),z[2],z[7]))
z=Z['all']; print('health lost: draw %.1f, 10 s %.1f, to the end %.1f'%(z[1]/z[2]/1e3,z[4]/z[5]/1e3,Z['late'][0]/z[7]/1e3))
