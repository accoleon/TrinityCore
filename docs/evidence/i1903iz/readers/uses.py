"""uses.py NAME=DB:RUN ...: Feral's Barkskin and Survival Instincts, one line a pull: when, ordered (o) or its own row (r), the bursts of throws (B at the first throw, hits and lost share on it) and its death; then the source of each use by what it stood at."""
import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)));from ours_throws import *
S=C.Counter();who=sys.argv[1];SP={22812:'Bark',61336:'SI',108271:'Astral',118038:'DbtS'}
for a in sys.argv[2:]:
    name,spec=a.split('=')
    for p in pulls(spec):
        g=next(k for k,v in p['role'].items() if v==who);E=[];O=[];bel=[]
        for t,gg,y,pl in p['c'].execute(f"select t,guid,type,payload from event where run_id=? and guid in({','.join(map(str,p['who']))}) and t between ? and ? and (type in('aura','taken','order','defensive_order'))",(p['run'],p['o']-1000,p['o']+int(p['dur']*1000)+1000)):
            if y=='aura' and gg!=g: continue
            d=json.loads(pl);s=(t-p['o'])/1000
            if y=='aura' and d['spell'] in SP and d['what']=='apply': E.append((s,SP[d['spell']]))
            elif y=='taken' and d['spell'] in(1234681,1235125) and d['kind']=='spell' and (not bel or s-bel[-1]>15): bel.append(s)
            elif y=='defensive_order' and gg==g and 'order_id' in d and 'what' not in d: O.append(s)
        T=[x for x in p['T'] if x[1]==who];out=[]
        for s,k in E:
            src='o' if any(abs(s-x)<.4 for x in O) else 'r';b=min((s-x for x in bel if s-x>-3.5),key=abs,default=99);ph=(s-30)%40.1
            w='bellow, before' if -3.5<b<=0 else 'bellow, 0-8 s after' if b<8 else 'throws' if ph<8 or ph>37 else 'other';S[k,{'o':'ordered','r':'own row'}[src],w]+=1;out.append((s,f"{k}/{src}"))
        for s,_,d in T:
            if d['outcome']=='normal': out.append((s,f"{(d['health_removed'])/d['max_hp']:.2f}"))
        for x in bel: out.append((x,'|'))
        print(name,p['party'],p['nth'],p['res'],'died',[round(x) for x,m in p['died'] if m==who],' '.join(f"{v}@{s:.0f}" for s,v in sorted(out)))
for k,v in sorted(S.items()): print(k,v)
