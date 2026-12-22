"""chance.py RUNID:NAME .. - the projected chance of a death at each gather's choice (alone / beside a fight) against what followed: gathers / with three deaths within 75 s; and what a wipe costs: seconds from
its first death to the next fight"""
import sys,sqlite3,json,re; from lib import *
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903jq/logs/worldserver/bots-events.sqlite?mode=ro',uri=True); nm=dict(c.execute('select guid,name from bot'))
T=C.defaultdict(lambda:[0,0]); cost=[]
for a in sys.argv[1:]:
    rid,n=a.split(':'); P=load(n)
    for t,g,pl in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='capacity'",(int(rid),)):
        s=nm[g][-2:]; p=P.get(s); x=json.loads(pl)
        if not p or x.get('result')!='decide': continue
        S=(t-p['T0'])/1000; d=[q for q,k,K,_ in p['rows'] if K=='death.died' and S<q<S+75]; q=round(100*x['proj_death_chance']); b=0 if q<10 else 10 if q<15 else 15 if q<20 else 20 if q<=25 else 26
        T['beside' if x.get('beside') else 'alone',b][0]+=1; T['beside' if x.get('beside') else 'alone',b][1]+=len(d)>=3
    for p in P.values():
        G=grid(p); d=sorted(t for t,k,K,_ in p['rows'] if K=='death.died'); i=0
        while i<len(d):
            g=[z for z in d if d[i]<=z<d[i]+60]; i+=len(g)
            if len(g)<4: continue
            nx=[y for y in G['act'] if y>g[-1]+8]; 
            if nx: cost.append(nx[0]-g[0])
for k,v in sorted(T.items()): print(k[0],{0:'below 10%',10:'10-14%',15:'15-19%',20:'20-25%',26:'above 25% (forced)'}[k[1]],f'{v[0]} gathers, {v[1]} wipes')
print('a wipe costs, s to the next fight: median',st.median(cost),'of',len(cost))
