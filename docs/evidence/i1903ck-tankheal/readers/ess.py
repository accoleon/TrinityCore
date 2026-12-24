import sys; ARG=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import defaultdict
import statistics as S, bisect
SID=int(ARG[0]); 
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); r=m.resolve_ref('26968381',wc)
a=[k for k,v in r.players().items() if v['spec']=='DeathKnight-Blood'][0]
BUF=[];_T=set()
for _s,_n in sorted((s,n) for n,f,s,e in r._event_pages('Buffs','Friendlies',False)):
    _e=[e for e in wc.page(_n)["data"]["reportData"]["report"]["events"]["data"] if e.get('targetID')==a]
    _ts={e['timestamp'] for e in _e}-_T; BUF+=[e for e in _e if e['timestamp'] in _ts]; _T|=_ts
BUF.sort(key=lambda e:e['timestamp'])
def tl(rows):  # (t,stacks)
    return [x[0] for x in rows],[x[1] for x in rows]
def at(T,t,d=0):
    i=bisect.bisect_left(T[0],t)-1; return T[1][i] if i>=0 else d
def reft(s):
    out=[];n=0
    for e in BUF:
        if e.get('targetID')==a and e['abilityGameID']==s:
            n={'applybuff':1,'removebuff':0}.get(e['type'],e.get('stack',n)); out.append((e['timestamp'],n))
    return tl(out)
def table(lbl,rows):
    G=defaultdict(list)
    for v,k in rows: G[k].append(v)
    for k in sorted(G): 
        if len(G[k])>=6: print(lbl,'gift',k[0],'ess',k[1],'hemo',k[2],'n',len(G[k]),'median hit/AP %.2f'%S.median(G[k]))
E1,G1,H1=reft(433925),reft(434153),reft(273947)
ap=sorted({(e['timestamp'],e['attackPower']) for e in r.events('Casts','Friendlies') if e.get('sourceID')==a and e.get('resourceActor')==1 and e.get('attackPower')}); A=tl(ap)
rows=[]
for e in r.events('DamageDone','Friendlies'):
    if e.get('sourceID')==a and e['type']=='damage' and e.get('abilityGameID')==SID and e['hitType']==1:
        t=e['timestamp']; rows.append(((e['amount']+e.get('absorbed',0))/at(A,t+1),(at(G1,t-60),at(E1,t-60),at(H1,t-60))))
# collapse hemostasis to 0/1/2+
f=lambda rows:[(v,(g,str(e) if e in(0,7) else '1-6',h)) for v,(g,e,h) in rows]
table('log',f(rows))
rows=[]
for db in('a15','a17'):
  o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
  for P in o.parties(24):
    g=[k for k,v in P.members.items() if v['spec']=='DeathKnight-Blood'][0]
    f1=lambda s: tl([(t,0 if w==2 else (st or 1)) for t,w,st in o.q('select t,what,stacks from member_aura where guid=? and run_id=? and spell=? order by id',g,P.run,s)])
    e1,g1,h1=f1(433925),f1(434153),f1(273947)
    w=tl(o.q('select t,ap/1000.0 from damage_white where guid=? and run_id=? and ap>0 order by t',g,P.run))
    for t,am,fl in o.q('select t,amount+absorbed,flags from damage_done where guid=? and run_id=? and t>=? and spell=? and source is null or (guid=? and run_id=? and t>=? and spell=? and source=0)',g,P.run,P.start,SID,g,P.run,P.start,SID):
        if fl&2: continue
        x=at(w,t+1)
        if x: rows.append((am/x,(at(g1,t-60),at(e1,t-60),at(h1,t-60))))
table('ours',f(rows))
