"""Projection of the escort rule on the recorded Earthwhisper Tenders of party run 1. Both sides are the same model, so its error is on
both: a Tender casts 2.5 s, waits 1.1 s and stands; an interrupt 1.25 s into a cast makes it walk 20 yd toward the tank's recorded
place in 5 s; with everyone over 42 yd away it follows. Rules:
  now       the interrupts as they came by the nearest living dealer's distance in party run 1 (8 yd 79%, 30 yd 33%, beyond 8%)
  stay N    N dealers go out and stay with it until it is in the stack (each kick 15 s apart)
  turns N   a dealer goes only with its interrupt back on arrival and leaves once it is spent; N at once beyond FAR yd
In the stack (12 yd) 77% of the casts are interrupted, as recorded. A dealer away hits one enemy with an area cast, a Tender in the
stack adds one to the others'. usage: project.py [START yd] [FAR yd] [HOLD ms/1000: an escort stays with this much cooldown left]"""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
import random
a_=[float(v) for v in sys.argv[1:4]]; START,FAR,HOLD=(a_+[12.,60.,4.][len(a_):])
R=pickle.load(open('/tmp/gu/dist.pkl','rb')); T=[r for r in R if r['e']==241814]
def walk(r,o,mode,N,al,at,seed):
    ser=r['ser']; n=len(ser); k0=next((i for i,a in enumerate(ser) if a),None)
    if k0 is None: return None
    rnd=random.Random(seed); x,y=ser[k0][1:3]; out=[];away=[];fin=0;state='cast';left=2.5;esc={};cd={};last=ser[k0];will=None
    deal=[g for g in o.names if g!=o.tank and o.names[g][:4]!='Kuko']
    for g in deal: cd[g]=max([z+15 for z,gg in o.k if gg==g and z<r['first']]+[0])
    for s in range(n):
        a=ser[s] or last; last=a; tx,ty=a[3],a[4]; now=r['first']+s
        if s<=k0: x,y=a[1],a[2]
        M={g:at(g,now) for g in deal if al(g,now)}; M={g:m for g,m in M.items() if m}
        for q in range(4):
            tt=now+q*.25; d=math.hypot(x-tx,y-ty)
            if state=='cast':
                if will is None:   # decided once a cast, 1.25 s into it
                    if left<=1.25:
                        if d<=12: will=rnd.random()<.77
                        else:
                            near=min([math.hypot(m[1]-x,m[2]-y) for g,m in M.items() if g not in esc],default=99); will=rnd.random()<(.79 if near<=8 else .33 if near<=30 else .08)
                            if mode!='now':
                                for g,e in esc.items():
                                    if not will and e<=tt+.6 and cd[g]<=tt+.6 and rnd.random()<.9: will=True; cd[g]=tt+15
                left-=.25
                if will: state='walk'; left=5.; will=None
                elif left<=0:
                    fin+=d>9.5; state='wait'; left=1.1; will=None
            elif state=='wait':
                left-=.25
                if left<=0: state='cast'; left=2.5
            else:
                left-=.25; v=1.0
                if d>4: x+=(tx-x)/d*min(v,d-3); y+=(ty-y)/d*min(v,d-3)
                if left<=0: state='cast'; left=2.5
        nm=min([math.hypot(m[1]-x,m[2]-y) for g in o.names if al(g,now) for m in [at(g,now)] if m],default=99); d=math.hypot(x-tx,y-ty)
        if nm>42 and state!='walk' and d>8: x+=(tx-x)/d*min(8,nm-41); y+=(ty-y)/d*min(8,nm-41); d=math.hypot(x-tx,y-ty)
        if mode!='now':
            for g in list(esc):
                if g not in M or d<=7.5 or mode=='turns' and cd[g]>max(now,esc[g])+HOLD: del esc[g]
            if d>(START if not esc else 7.5) and (state!='walk' or esc):
                want=N if d>FAR else 1
                c=sorted((math.hypot(m[1]-x,m[2]-y),g) for g,m in M.items() if g not in esc)
                for yd,g in c:
                    tr=.5+max(0,yd-5)/7.5
                    if len(esc)>=min(want,max(1,len(M)-1)) or yd>70: break
                    if mode=='turns' and cd[g]>now+tr+2: continue
                    esc[g]=now+tr
        out.append(d); away.append(list(esc))
    return out,away,fin
A=C.defaultdict(lambda:C.Counter()); O_=C.defaultdict(list); stands={}; RULES=[('now','now',0),('stay 1','stay',1),('stay 2','stay',2),('turns 1','turns',1),('turns 2','turns',2)]
for n in PARTIES:
    o=load(n); pl={g:[(t,x,y) for t,gg,k,x,y,p in o.ev if gg==g and x] for g in o.names}; ti={g:[a[0] for a in v] for g,v in pl.items()}; dd=C.defaultdict(list); o.k=[(t,g) for t,g,p in o.kick]
    for t,g,k,x,y,p in o.ev:
        if k=='death/died': dd[g].append((t,0))
        elif k=='death/revived': dd[g].append((t,1))
    mem={}
    def at(g,t):
        if (g,t) not in mem:
            i=bisect.bisect(ti[g],t); c=[pl[g][j] for j in(i-1,i) if 0<=j<len(pl[g]) and abs(pl[g][j][0]-t)<4]; mem[g,t]=min(c,key=lambda a:abs(a[0]-t)) if c else None
        return mem[g,t]
    def al(g,t):
        a=[z for z in dd[g] if z[0]<=t]; return not a or a[-1][1]
    grp=C.defaultdict(set)
    for t,g,k,x,y,p in o.ev:
        if k=='damage/done' and p.get('target_entry') and p['kind']!='periodic' and g!=o.tank and o.names[g][:4]!='Kuko': grp[(g,p['spell'],round(t*5))].add(p['target_guid'])
    big=C.Counter()
    for (g,sp,t),v in grp.items(): big[sp]=max(big[sp],len(v))
    area=[(t/5,g,len(v),v) for (g,sp,t),v in grp.items() if big[sp]>=4]
    for r in sorted((r for r in T if r['p']==n and r['dead'] and r['end']-r['first']>=8),key=lambda r:r['first']):
        idx=stands.setdefault((n,round(r['first']/25)),len(stands)); half='tuning' if idx%2 else 'judging'; ar=[z for z in area if r['first']<=z[0]<=r['end']]
        rec=[a[0] if a else None for a in r['ser']]; B=A[half,'recorded']; v=[d for d in rec if d is not None]; B['near']+=sum(d<=9.5 for d in v); B['sec']+=len(v); B['n']+=1; O_[half,'recorded'].append(sum(d>9.5 for d in v))
        for name,mode,N in RULES:
            acc=0
            for seed in range(6):
                w=walk(r,o,mode,N,al,at,seed*7919+int(r['g'][-4:],16))
                if not w: continue
                dist,aw,fin=w; B=A[half,name]; B['near']+=sum(d<=9.5 for d in dist); B['sec']+=len(dist); B['fin']+=fin; B['n']+=1; B['away']+=sum(map(len,aw)); acc+=sum(d>9.5 for d in dist)/6
                if len(dist): 
                    for t,g,m,tg in ar:
                        s=min(int(t-r['first']),len(dist)-1); inrec=r['g'] in tg; e=1 if g in aw[s] else m+(1 if dist[s]<=9.5 and not inrec and m>=3 else 0)-(1 if dist[s]>9.5 and inrec and m>1 else 0); B['hits']+=e; B['casts']+=1
            O_[half,name].append(acc)
print('start',START,'two beyond',FAR,'leaves with over',HOLD,'s of cooldown; stands',len(stands))
for half in('tuning','judging'):
    for name in ['recorded']+[r[0] for r in RULES]:
        B=A[half,name]; q=sorted(O_[half,name]); print('%-8s %-8s Tenders %2d in the stack %3.0f%% | s outside mean %4.1f median %4.1f p90 %4.1f'%(half,name,len(q),100*B['near']/B['sec'],st.mean(q),st.median(q),q[int(.9*len(q))])+('' if name=='recorded' else ' | finished outside %.2f each | enemies an area cast %.2f | dealer-seconds away %.1f each'%(B['fin']/B['n'],B['hits']/max(1,B['casts']),B['away']/B['n'])))
