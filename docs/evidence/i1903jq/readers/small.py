"""small.py RUN DB RUNID - the fights that begin with one to three creatures: how the pull was made (chain result, capacity's decision and its reason)"""
import sys,sqlite3,json; from lib import *
P=load(sys.argv[1]); c=sqlite3.connect(f'file:{W}{sys.argv[2]}?mode=ro',uri=True); rid=int(sys.argv[3])
name={g:n[-2:] for g,n in c.execute('select guid,name from bot')}
cap=C.defaultdict(list)
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='capacity'",(rid,)): 
    if name[g] in P: cap[name[g]].append(((t-P[name[g]]['T0'])/1000,json.loads(p)))
R={20:C.Counter(),24:C.Counter()}; S={20:C.Counter(),24:C.Counter()}; ch={20:C.defaultdict(list),24:C.defaultdict(list)}; n=C.Counter()
for s,p in P.items():
    G=grid(p); lv=p['level']; n[lv]+=1
    for t,d in cap[s]:
        if d['result']=='decide': R[lv][(d['reason'],'forced' if d.get('forced') else '')]+=1; ch[lv][d['reason']].append(d['chosen'])
    pl=[(t,d) for t,_,k,d in p['rows'] if k=='pull.chain' and d['result'] in('nothing_to_gather','way_pull','gathered')]
    for i,(t,d) in enumerate(pl):
        e=pl[i+1][0] if i+1<len(pl) else 1e9
        sec=[len(G['A'][x]) for x in G['act'] if t<=x<e]
        S[lv][d['result'],'n']+=1; S[lv][d['result'],'s<=3']+=sum(0<x<=3 for x in sec); S[lv][d['result'],'s']+=len(sec); ch[lv][d['result']].append(max(sec or [0]))
for lv in R:
    print(f'+{lv} capacity decisions a party',[(k,round(v/n[lv],1),'chosen median',st.median(ch[lv][k[0]])) for k,v in R[lv].most_common(12)])
    print('    chains a party: ',{r:(round(S[lv][r,'n']/n[lv],1),'s',round(S[lv][r,'s']/n[lv]),'s with 1-3',round(S[lv][r,'s<=3']/n[lv]),'most alive: median',st.median(ch[lv][r] or [0])) for r in('gathered','nothing_to_gather','way_pull')})
