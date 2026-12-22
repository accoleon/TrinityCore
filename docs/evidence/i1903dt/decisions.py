from load import *
P=load()
pairs=[]
refuse=collections.Counter(); agg=collections.defaultdict(list)
for k,v in P.items():
    dec={}
    for t,p in v['rows']:
        if p.get('result')=='decide': dec[p['seq']]=(t,p)
        if p.get('result')=='outcome' and p['seq'] in dec:
            d=dec[p['seq']][1]
            cand=d['candidates'].split()
            ref=cand[-1] if cand[-1].endswith('-') and len(cand)>1 else ''
            mem=[m.split(':') for m in p['members'].split()]
            agg[(d['route_pulls'],d['chosen'],d['forced'])].append((p,d,ref,mem))
print("pulls|n|forced|cnt|kill/wipe/reset|refused next|proj_kill|fight|proj_inflow k|inflow(tank) k|tankmin|low member med|proj dmg|dmg|deaths")
for k,L in sorted(agg.items(),key=lambda kv:-len(kv[1])):
    m=st.median
    oc=collections.Counter(p['outcome'] for p,_,_,_ in L)
    rf=collections.Counter(r for _,_,r,_ in L).most_common(2)
    print(*k,len(L),dict(oc),rf,round(m(d['proj_kill_s'] for _,d,_,_ in L)),round(m(p['fight_s'] for p,_,_,_ in L)),round(m(d['proj_inflow'] for _,d,_,_ in L)/1e3),round(m(p['inflow'] for p,_,_,_ in L)/1e3),round(m(p['tank_min_pct'] for p,_,_,_ in L)),round(m(min(float(x[3]) for x in mm) for _,_,_,mm in L)),round(m(p['proj_damage'] for p,_,_,_ in L)/1e6,2),round(m(p['damage'] for p,_,_,_ in L)/1e6,2),round(sum(sum(x[4]!='inf' for x in mm) for _,_,_,mm in L)/len(L),2),sep='|')
