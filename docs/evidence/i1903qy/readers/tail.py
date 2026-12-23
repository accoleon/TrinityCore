"""tail.py: the field's fight seconds by the creatures struck in them (3 s window): seconds, damage a second; and what the 1-2 creature stretches are on"""
import sys,json,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
N={241869:'Avatar',241874:'Frostfang',241872:'Mauler',241911:'Rumbler',241876:'Revenant',250478:'Squall',246591:'Tomb'}
rows=[]
def go(n,a,b,d,fs):
    sec=C.defaultdict(set);dm=C.Counter();who=C.defaultdict(C.Counter)
    for t,sp,npc,key,am in d:
        s=int(t); dm[s]+=am
        if npc!=246591: 
            for q in(s-1,s,s+1): sec[q].add((npc,key))
    bk=lambda k: '0' if k==0 else '1-2' if k<3 else '3-5' if k<6 else '6-11' if k<12 else '12+'
    S=C.Counter();D=C.Counter()
    for s in fs: x=bk(len(sec[s])); S[x]+=1; D[x]+=dm[s]
    print(n,'fight',len(fs),' '.join(f"{k}: {S[k]}s {D[k]/1e6/max(S[k],1):.2f}M/s" for k in('1-2','3-5','6-11','12+')))
    rows.append((n[:3],S,D))
    # stretches with 1-2
    st=None
    for s in list(fs)+[10**9]:
        low=s<10**9 and len(sec[s])<3
        if low and st is None: st=[s,s,0]
        elif low: st[1]=s
        elif st:
            if st[1]-st[0]>=6:
                c=C.Counter()
                for t,sp,npc,key,am in d:
                    if st[0]<=t<=st[1]+1: c[N.get(npc,npc)]+=am/1e6
                print('     ',st[0],st[1]-st[0]+1,'s',{k:round(v,1) for k,v in c.most_common(4)})
            st=None
R=json.load(open('/tmp/qy/ref21.json'))
done=[(x[0],x[1],x[2],x[3],x[5]) for x in R['done']]
sp=keys.spans([x[0] for x in done]+[x[0] for x in R['taken'] if x[2]])
go('log +21',570,735,[x for x in done if 570<=x[0]<735],[s for s in range(570,735) if any(p<=s<=q for p,q in sp)])
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    if P['lv']!=20: continue
    o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else None
    A=[f(r) for r in(16,17) if f(r)]; B=[f(r) for r in(25,26,27) if f(r)]
    a,b=min(A),min(B)
    d=[(e[0],P['mem'].get(e[1]),e[4].get('target_entry'),e[4].get('target_guid'),e[4]['amount']) for e in P['ev'] if e[2]=='damage' and e[3]=='done' and e[1] in P['mem'] and a<=e[0]<b]
    go(S+' '+P['s'],a,b,d,[s for s in range(int(a),int(b)) if o['cls'][s]=='fight'])
for g in('log','qr ','qf '):
    r=[x for x in rows if x[0]==g]; n=len(r)
    print(g,{k:(round(sum(x[1][k] for x in r)/n),round(sum(x[2][k] for x in r)/1e6/max(1,sum(x[1][k] for x in r)),2)) for k in('1-2','3-5','6-11','12+')})
