# replay_in.py: the recorded pulls (pulls.pkl, rows.pkl, ves.pkl) as the input of replay.cpp: bellow landings, every use of each cooldown, the members at each bellow.
from stand import *
import pickle
R=pickle.load(open("rows.pkl","rb"))
CD={498:60,642:210,108271:120,198103:180,118038:120,1966:15,31821:180,97462:180,6940:120,1022:300,1291894:120}
for p in P:
    cs=casts(p)+[(t,n,1291894,None) for t,n,fe,ty,d in p['ev'] if d.get('spell')==1291894 and (fe,ty)==('trinket','used')]
    cs+=[(t,n,d['spell'],d.get('target')) for t,n,fe,ty,d in p['ev'] if (fe,ty)==('controller','order') and d.get('kind')=='external' and d.get('state')=='fired']
    print('pull',p['id'].replace(' ','_'))
    print('land',*[round(b[0][0]*1000) for b in bellows(p)])
    for s,c in CD.items():
        l=max([t for t,_,x,_ in cs if x==s and t<0],default=None)
        left=0 if l is None else max(0,round((l+c)*1000))
        print('ready',s,left if not (s==1291894 and p['id'].startswith('po')) else 0)
    V=pickle.load(open('ves.pkl','rb'))[p['id']]
    for x,ts in CD.items():
        us=sorted({round(t*1000) for t,_,y,_ in cs if y==x} if x!=1291894 else {round(t*1000) for t in V})
        print('uses',x,*us)
    for t,n,x,tg in cs:
        if x in(6940,1022) : print('ext',x,round(t*1000),str(tg).replace(' ','_'))
    # an own defensive pressed too early to stand over the next bellow: the row's or an order's answer to a throw or low health
    dur={498:8,642:8,108271:12,198103:30,118038:8,1966:6}; B=[b[0][0] for b in bellows(p)]; seen=set()
    for t,_,x,_ in cs:
        nx=min((b for b in B if b>=t),default=None)
        if x in dur and t>0 and nx and nx-t>dur[x] and (x,round(t/3)) not in seen: seen.add((x,round(t/3))); print('spent',x,round(t*1000))
    for r in R:
        if r['p']!=p['id']: continue
        k=r['died'] is not None
        print('at',r['i'],r['m'],round(100*r['hp']/r['mx']),int(r['died'] is not None),int(k),'+'.join(x for x in r['st'] if x not in('DStance','AMZ','LoH','EShield')) or '-')
