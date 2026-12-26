"""presses.py DB:RUN... [--until S]: ours, every external: presses a minute of the healer's class, the target's health at the press (last sample or hit before it), tank share; the state of every external order"""
import sqlite3,json,sys,collections as C,statistics as S
EX={633:'Lay on Hands',471195:'Lay on Hands',6940:'Blessing of Sacrifice',1022:'Blessing of Protection',47788:'Guardian Spirit',98008:'Spirit Link Totem'}; HE={65:'Paladin',257:'Priest',264:'Shaman'}; TK=(250,581,104,268,66,73)
a=sys.argv[1:]; until=1e9
if '--until' in a: i=a.index('--until'); until=float(a[i+1]); del a[i:i+2]
P=C.defaultdict(list); M_=C.Counter(); O=C.Counter()
for sp in a:
    db,rn=sp.rsplit(':',1); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); rn=int(rn)
    for k,i,rt,st,en in d.execute('select id,instance_id,route,started_ms,ended_ms from keystone_run where run_id=?',(rn,)).fetchall():
        M={g:(n,s) for g,n,s in d.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; h=next((g for g in M if M[g][1] in HE),None)
        if not h: continue
        last=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,i)).fetchone()[0] or st; end=min(last,en or last,st+until*1000); rte=(rt or '')[-8:]
        M_[HE[M[h][1]],rte]+=(end-st)/60000
        got=[]
        for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type in('external_cast','full_heal') and t between ? and ? order by t",(rn,i,st,end)):
            q=json.loads(p); s=q.get('spell')
            if q.get('what')=='refused' or s not in EX or g!=h: continue
            s=633 if s==471195 else s
            if any(x==s and t-u<1500 for u,x in got): continue
            got.append((t,s)); n=q.get('target'); m=q.get('target_guid') or next((g for g in M if M[g][0]==n),None)
            w=d.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,m,t)).fetchone(); v=d.execute('select t,hp,max_hp,health_removed from damage_taken where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,m,t)).fetchone()
            hp=q.get('hp_pct') if q.get('hp_pct') is not None else 100*w[0]/w[1] if w else 100
            P[s,HE[M[h][1]],rte].append((hp,m in M and M[m][1] in TK,m==h))
        for p, in d.execute("select payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%\"kind\":\"external\"%' and t between ? and ?",(rn,i,st,end)):
            q=json.loads(p)
            if q['state'] in('landed','refused','cancelled','missed','expired'): O[EX.get(q['spell'],q['spell']),q['state'],q['reason']]+=1
for s in sorted({k[0] for k in P}):
    for c in sorted({k[1] for k in P if k[0]==s}):
        for rte in sorted({k[2] for k in P if k[:2]==(s,c)})+['all']:
            w=[x for k,v in P.items() if k[:2]==(s,c) and rte in(k[2],'all') for x in v]; m=sum(v for k,v in M_.items() if k[0]==c and rte in(k[1],'all')); h=sorted(x[0] for x in w)
            print(f"{EX[s]} | {c} | {rte} | {len(w)} in {m:.0f} min | {len(w)/m:.3f} a minute | health at press quartiles {h[len(h)//4]:.0f}/{S.median(h):.0f}/{h[3*len(h)//4]:.0f} | tank {sum(x[1] for x in w)} self {sum(x[2] for x in w)}")
for k,v in sorted(O.items(),key=str): print('order',*k,v)
