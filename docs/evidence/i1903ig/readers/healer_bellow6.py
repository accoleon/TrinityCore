# the healer from bellow 6: its casts (seconds from the hit) and target, self healing in 6 s, death
import json,sqlite3,sys,collections,statistics as st
N={1064:'CH',77472:'HW',8004:'HS',61295:'Rip',73685:'UL',5394:'HST',108271:'AS',98008:'SLT',108280:'HTT',114052:'Asc',444995:'Surg',108270:'SBT',198103:'EE',188443:'CL'}
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set(); W=collections.defaultdict(list)
for e,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); g=next(x for x,n in m.items() if n.startswith('Kuko')); me=m[g]
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and feature='heal' and type='done'",(run,g,a,b)):
        j=json.loads(p)
        if j['target']==me and j['spell'] in(1064,77472): W[j['spell']].append(j['amount']/j['target_max_hp']*100)
    h=c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') and payload like '%\"kind\":\"spell\"%' order by t limit 1",(run,g,a+203000,a+216000)).fetchone()
    if not h: print(me[-2:],res,'no bellow 6 taken'); continue
    T=h[0]; j=json.loads(h[1]); casts=[]
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in('cast_verified','cast_unverified') order by t",(run,g,T-6000,T+7500)):
        k=json.loads(p); s=k['spell']
        if s in N: casts.append(f"{N[s]}{'*' if me in str(k.get('target','')) else ''} {(t-T)/1e3:+.1f}")
    sh=sum(json.loads(p)['effective'] for p, in c.execute("select payload from event where run_id=? and type='done' and feature='heal' and t between ? and ? and payload like ?",(run,T,T+6000,f'%"target":"{me}"%')))
    d=c.execute("select t from event where run_id=? and guid=? and type='died' and t between ? and ?",(run,g,T-500,T+9000)).fetchone()
    print(me[-2:],res,f"left {j['hp']/j['max_hp']*100:.0f}% healed on it in 6 s {sh/j['max_hp']*100:.0f}% {'DIED +%.1f'%((d[0]-T)/1e3) if d else 'lived'} |",', '.join(casts))
print({N[k]:f"{st.median(v):.0f}% of its health, n {len(v)}" for k,v in W.items()})
