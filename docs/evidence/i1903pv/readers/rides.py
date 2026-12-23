import json,collections as C,sys,bisect
PL={}
D=json.load(open('/tmp/pv/ref.json')); tot=C.Counter(); rows=[]
def track(R):
    P=C.defaultdict(dict)
    for ty in('Casts','Healing','DamageDone'):
        for e in R[ty]:
            if 'x' not in e or 'resourceActor' not in e: continue
            a=e.get('sourceID') if e['resourceActor']==1 else e.get('targetID')
            if e['resourceActor']==1 and e.get('sourceInstance') or e['resourceActor']==2 and e.get('targetInstance'): continue
            if a in PL: P[a][round((e['timestamp']-R['start'])/1000,2)]=(e['x']/100,e['y']/100)
    return {a:sorted((t,)+p for t,p in v.items()) for a,v in P.items()}
if __name__=='__main__':
  for run,R in D.items():
    PL={int(k):v for k,v in R['players'].items()}; T=track(R)
    fight=sorted((e['timestamp']-R['start'])/1000 for e in R['DamageDone'] if e.get('sourceID') in PL)   # first page only
    cast=C.defaultdict(list)
    for e in R['Casts']:
        if e.get('sourceID') in PL and e['type']=='cast': cast[e['sourceID']].append((round((e['timestamp']-R['start'])/1000,2),e['abilityGameID']))
    dead=[((e['timestamp']-R['start'])/1000,e.get('targetID')) for e in R['Deaths']]
    for a,v in T.items():
        # thin to >=1 s apart, chain steps with speed 11.5..17 yd/s, total >= 45 yd and >= 3.5 s
        q=[v[0]]
        for p in v[1:]:
            if p[0]-q[-1][0]>=1: q.append(p)
        i=0; 
        while i<len(q)-1:
            j=i; yd=0
            while j<len(q)-1:
                s=((q[j+1][1]-q[j][1])**2+(q[j+1][2]-q[j][2])**2)**.5; dt=q[j+1][0]-q[j][0]
                if 10.5<=s/dt<=17: yd+=s; j+=1
                else: break
            if j>i and yd>=45 and q[j][0]-q[i][0]>=3.5: rows.append((run,R['level'],PL[a],q[i][0],q[j][0],yd,q[i][1:],q[j][1:],[c for t,c in cast[a] if q[i][0]<=t<=q[j][0]][:8])); i=j
            else: i+=1
  for r in rows: print(r[0],'+%d'%r[1],r[2][0],r[2][1],'%.0f-%.0f'%r[3:5],'%.0f yd'%r[5],'%.1f/s'%(r[5]/(r[4]-r[3])),'(%.0f,%.0f)->(%.0f,%.0f)'%(r[6]+r[7]),r[8])
  print(len(rows),'in',len({r[0] for r in rows}),'runs of',len(D)); print(C.Counter(r[2][0] for r in rows).most_common())
