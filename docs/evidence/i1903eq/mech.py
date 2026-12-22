"""The own heals and absorbs of three cached +24 Brewmasters and the rules behind them: Celestial Fortune chance, Vital Flame per source, Leech.
Usage: mech.py SCRATCH_DIR"""
import sys
S=sys.argv[1]
import json,collections,bisect,statistics as st
def series(ev):
    ev=sorted(ev); c=[0]
    for _,a in ev: c.append(c[-1]+a)
    return [a for a,_ in ev],c
def W(s,a,b): return s[1][bisect.bisect_right(s[0],b)]-s[1][bisect.bisect_right(s[0],a)]
tot=lambda h:h.get('amount',0)+h.get('overheal',0)+(h.get('absorbed') or 0)
for code in('Rq8vjW6TXLaMwYPA','vR8tTGzc4XkYZJBN','GTX9FJpVA7yBbQYc'):
    o=json.load(open(f'{S}/ref-{code}.json')); D=json.load(open(f'{S}/dd-{code}.json')); T=o['tank'][0]; N={int(k):v[0] for k,v in o['ab'].items()}
    dur=(o['meta']['endTime']-o['meta']['startTime'])/6e4
    raw=sum(d.get('amount',0)+(d.get('absorbed')or 0) for d in o['dt'] if d['type']=='damage' and d.get('targetID')==T and d['abilityGameID']!=124255)
    print('=====',code,'tank',T,'%.1f min'%dur,'raw %.0fM'%(raw/1e6),[ {k:i.get(k) for k in('critMelee','leech','agility','versatilityHealingDone')} for i in o['info'] if i['sourceID']==T])
    g=collections.defaultdict(list)
    for h in o['hl']:
        if h['sourceID']==T and h.get('targetID')==T and h['type'] in('heal','absorbed'): g[h['abilityGameID']].append(h)
    for k,v in sorted(g.items(),key=lambda x:-sum(h.get('amount',0) for h in x[1]))[:18]:
        e=sum(h.get('amount',0) for h in v); r=sum(map(tot,v)); nc=[tot(h) for h in v if h.get('hitType')!=2]
        print(f"  {k:8} {N.get(k,'')[:26]:26} n/min {len(v)/dur:7.1f} eff/100 {100*e/raw:5.2f} raw/100 {100*r/raw:5.2f} over% {100*(r-e)/r:3.0f} mean {r/len(v):8.0f} noncrit med {st.median(nc) if nc else 0:8.0f} crit% {100*sum(h.get('hitType')==2 for h in v)/len(v):3.0f}")
    # CF
    b=collections.defaultdict(list)
    for h in o['hl']:
        if h.get('targetID')==T and h['type']=='heal': b[h['timestamp']].append(h)
    n=m=0; ln=lm=0
    for l in b.values():
        cf=[tot(h) for h in l if h['abilityGameID']==216521]
        for h in l:
            x=tot(h)
            if h['abilityGameID'] in(216521,98021) or x<100: continue
            hit=next((i for i,c in enumerate(cf) if abs(c-.7*x)<=1.5),None) if True else None
            if hit is not None: cf.pop(hit)
            if h['abilityGameID']==143924: ln+=1; lm+=hit is not None
            else: n+=1; m+=hit is not None
    print('  Celestial Fortune chance %.3f of %d heals; after Leech %d of %d'%(m/n,n,lm,ln))
    vf=[[h['timestamp'],tot(h),0] for h in o['hl'] if h['abilityGameID']==1263408 and h.get('targetID')==T]; vt=[v[0] for v in vf]
    nn=collections.Counter(); mm=collections.Counter()
    for d in D:
        x=d.get('amount',0)+(d.get('absorbed')or 0)
        if d['type']!='damage' or x<200 or d['sourceID']!=T: continue
        a=d['abilityGameID']; nn[a]+=1; i=bisect.bisect_left(vt,d['timestamp'])
        while i<len(vf) and vt[i]<=d['timestamp']+80:
            if not vf[i][2] and abs(vf[i][1]-.52*x)<=1.5: vf[i][2]=1; mm[a]+=1; break
            i+=1
    print('  Vital Flame at 0.52:',{(k,N.get(k)):f'{mm[k]}/{nn[k]}' for k,_ in nn.most_common(40) if int(o['ab'][str(k)][1])&12 or mm[k]>9})
    L=[(h['timestamp'],tot(h)) for h in o['hl'] if h['abilityGameID']==143924 and h['sourceID']==T]
    dmg=series((d['timestamp'],d.get('amount',0)) for d in D if d['type']=='damage' and d['sourceID']==T)
    heal=series((h['timestamp'],h.get('amount',0)) for h in o['hl'] if h['type']=='heal' and h['sourceID']==T and h.get('targetID')==T and h['abilityGameID']!=143924)
    def quiet(t): i=bisect.bisect_left(dmg[0],t-45); return i>=len(dmg[0]) or dmg[0][i]>t+25
    P=[(p-1212,p,l) for p,l in L if quiet(p) and quiet(p-1212) and W(dmg,p-1212,p)]
    if P:
        k=st.median(l/W(dmg,a,b) for a,b,l in P)
        print('  Leech pct %.4f: of %d quiet ticks damage alone %d, damage and own heals %d'%(k,len(P),sum(abs(k*W(dmg,a,b)-l)<=max(2,.01*l) for a,b,l in P),sum(abs(k*(W(dmg,a,b)+W(heal,a,b))-l)<=max(2,.01*l) for a,b,l in P)))
    for x in(1242197,): print('  Oxen',x,N.get(x),[(h['timestamp'],h['targetID'],h.get('amount'),h.get('overheal')) for h in o['hl'] if h['abilityGameID']==x][:5])
