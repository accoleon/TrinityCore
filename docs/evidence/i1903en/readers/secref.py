import refs,sec,pickle,collections
sec.ours=False
O=[]
for i in ('26582959','27596246','27681167','27700909','22980036','22537757','24884139','26135323','27351116'):
    R=refs.get(i); pl=R.players(); H=R.by_role('healer')[0]; ids={}
    n=0
    for a,p in pl.items():
        r=p['role']; 
        if r=='dps': n+=1; r=f'dps{n}'
        ids[a]=r
    pos={r:[(int(x[0]*1000),x[1],x[2],0) for x in R.positions().get(f'{a}.0',[])] for a,r in ids.items()}
    hp={r:[(int(x[0]*1000),x[4],x[5]) for x in R.positions().get(f'{a}.0',[]) if x[5]] for a,r in ids.items()}
    fight=[int(R.fs(e['timestamp'])*1000) for dt,ho in (('DamageDone','Friendlies'),('DamageTaken','Friendlies')) for e in R.events(dt,ho,check=False) if e['type']=='damage' and e.get('sourceID')!=e.get('targetID')]
    B=[];C=[];beg=None;lastg=-9999
    for e in R.events('Casts','Friendlies',check=False):
        if e.get('sourceID')!=H: continue
        t=int(R.fs(e['timestamp'])*1000); s=e['abilityGameID']
        if e['type']=='begincast': beg=(t,s)
        elif e['type']=='cast':
            if s in refs.mc.NOT_A_CAST: continue
            if beg and beg[1]==s and t-beg[0]<4000: B.append([beg[0],max(t,beg[0]+sec.GCD)]); C.append((beg[0],s,'bar',t-beg[0])); lastg=beg[0]; beg=None
            else:
                C.append((t,s,'inst',0))
                if s not in sec.OFFGCD and s!=1 and t-lastg>=900: B.append([t,t+sec.GCD]); lastg=t
        
    rows=sec.table(0,max(fight),fight,pos,hp,B,{})
    O.append(dict(set='ref',id=i,label=R.label,spec=pl[H]['spec'],rows=rows,casts=C)); print(i,R.label,pl[H]['spec'],len(rows),flush=True)
pickle.dump(O,open('sec_ref.pkl','wb'))
