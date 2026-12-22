"""The own heals of the archived Brewmasters: rate per active minute, amount, critical hits, overheal, per 100 of the hits before absorbs;
how often a heal is followed by Celestial Fortune; which spells Vital Flame answers.   Usage: ours.py SCRATCH_DIR"""
import sqlite3,json,collections,sys
S=sys.argv[1]; NAMES=dict((int(k),v[0]) for k,v in json.load(open(f'{S}/ref-Rq8vjW6TXLaMwYPA.json'))['ab'].items())
for db in('df','dg','dj'):
    q=sqlite3.connect(f'file:{S}/{db}.sqlite?mode=ro',uri=True); tanks={g for g,in q.execute('select guid from bot where class=10')}; gn={f'Player-1-{g:08X}':g for g in tanks}
    raw=0; tt=collections.defaultdict(list)
    for g,t,p in q.execute("select guid,t,payload from event where type='taken' and guid in(select guid from bot where class=10)"):
        x=json.loads(p); tt[g].append(t)
        if x['spell']!=124255: raw+=x['damage']+x['absorbed']
    mins=sum(sum(min(b-a,10000) for a,b in zip(v,v[1:]) if b-a<10000) for v in tt.values())/6e4
    n=collections.Counter(); e=collections.Counter(); r=collections.Counter(); c=collections.Counter(); m=collections.Counter(); at=collections.defaultdict(list); dn=collections.Counter(); dm=collections.Counter(); seen=collections.defaultdict(list)
    for t,g,f,p in q.execute("select t,guid,feature,payload from event where subsystem='Combat' and type='done' and feature in('heal','damage') order by id"):
        x=json.loads(p)
        if f=='damage':
            if g in tanks and x['amount']>=200: dn[x['spell']]+=1; seen[g].append((x['spell'],x['amount'],t)); del seen[g][:-40]
            continue
        if x['target_guid'] not in gn: continue
        at[gn[x['target_guid']],t].append((x['spell'],g in tanks,x['amount']))
        if g not in tanks: continue
        s=x['spell']; n[s]+=1; e[s]+=x['effective']; r[s]+=x['amount']; c[s]+=x['crit']
        if s==1263408:
            for i in range(len(seen[g])-1,-1,-1):
                sp,a,u=seen[g][i]
                if t-u>400: break
                if min(abs(x['amount']/a-.4874),abs(x['amount']/a-.52))<.003: dm[sp]+=1; seen[g].pop(i); break
    h=k=0
    for l in at.values():
        cf=[a for s,_,a in l if s==216521]
        for s,_,a in l:
            if s in(216521,143924,1231418,1232065) or a<100: continue
            h+=1; j=next((j for j,v in enumerate(cf) if abs(v-.7*a)<=1.5),None)
            if j is not None: k+=1; cf.pop(j)
    print(f'===== {db} hits before absorbs {raw/1e6:.0f}M, {mins:.0f} active minutes; Celestial Fortune after {100*k/h:.1f}% of {h} heals')
    for s,_ in e.most_common(12): print(f"  {s:8} {NAMES.get(s,'')[:26]:26} n/min {n[s]/mins:7.1f} eff/100 {100*e[s]/raw:5.2f} raw/100 {100*r[s]/raw:5.2f} over% {100-100*e[s]/max(1,r[s]):3.0f} mean {r[s]/n[s]:8.0f} crit% {100*c[s]/n[s]:3.0f}")
    print('  Vital Flame answers',{f"{s} {NAMES.get(s,'')}":f'{dm[s]}/{dn[s]}' for s,_ in dn.most_common(26) if dm[s]>.2*dn[s]})
