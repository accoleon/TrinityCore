# damage a second by spell over the ridge fight up to the Avatar's death, a dealer's own log beside its keys; hits an event, casts a minute. usage: ridgespells.py DB RUN SPEC
import sys,importlib.util,importlib.machinery,sqlite3,pickle,json,collections as C
a=sys.argv[1:]; sys.argv=['x']; W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
from parts import *
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
sp=a[2]; ID={'Rogue-Subtlety':261,'Warrior-Arms':71,'Mage-Arcane':62,'Shaman-Elemental':262}[sp]; LD=C.Counter(); LN=C.Counter(); LC=C.Counter(); ls=0; name={}
for route in ('blood','log-23320902','log-23351536','log-24460440','log-24953478'):
    rn=logrun(route); b=log(route,refs)['b']; p=[p for p,(x,o) in K[rn]['pl'].items() if x==sp]
    if not p: continue
    r=mc.resolve_ref(str(rn),cache); act,ab=r.master(); pets={k for k,v in act.items() if isinstance(v,dict) and v.get('petOwner')==p[0]}|{p[0]}; ls+=b[4]-b[3]
    for i,v in ab.items(): name[i]=v.get('name') if isinstance(v,dict) else v
    for e in r.events('DamageDone','Friendlies',check=False):
        if e.get('type')!='damage' or e.get('sourceID') not in pets: continue
        t=r.fs(e['timestamp'])
        if b[3]<=t<=b[4]: LD[name.get(e['abilityGameID'])]+=e.get('amount',0)+e.get('absorbed',0); LN[name.get(e['abilityGameID'])]+=1
    for c in {(c[0],c[2]) for c in K[rn]['casts'] if c[1]==p[0] and b[3]<=c[0]<=b[4] and c[3]=='cast'}: LC[name.get(c[1])]+=1
d=sqlite3.connect(f"file:{a[0]}?mode=ro",uri=True); run=int(a[1]); OD=C.Counter(); ON=C.Counter(); OC=C.Counter(); os_=0
for kid,inst,route,st in d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x or not x['b'][3] or not x['b'][4]: continue
    A,Z=st+x['b'][3]*1000,st+x['b'][4]*1000
    for g, in d.execute("select guid from keystone_member where keystone_run=? and spec=?",(kid,ID)):
        os_+=(Z-A)/1000
        for q,m,n in d.execute("select spell,sum(amount),count(*) from damage_done where run_id=? and guid=? and t between ? and ? group by 1",(run,g,A,Z)): OD[name.get(q,q)]+=m or 0; ON[name.get(q,q)]+=n
        for q,n in d.execute("select json_extract(payload,'$.spell'),count(*) from event_row where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ? group by 1",(run,g,A,Z)): OC[name.get(q,q)]+=n
print(sp,'log',round(sum(LD.values())/ls/1e3),'k/s over',round(ls),'s | ours',round(sum(OD.values())/os_/1e3),'k/s over',round(os_),'s')
for k,_ in (LD+C.Counter({q:v*ls/os_ for q,v in OD.items()})).most_common(24): print(f"  {str(k)[:34]:34s} k/s {LD[k]/ls/1e3:5.0f} {OD[k]/os_/1e3:5.0f} | hits a s {LN[k]/ls:5.2f} {ON[k]/os_:5.2f} | k a hit {LD[k]/max(1,LN[k])/1e3:5.0f} {OD[k]/max(1,ON[k])/1e3:5.0f} | casts a min {LC[k]*60/ls:4.1f} {OC[k]*60/os_:4.1f}")
print('  casts only', {k:(round(LC[k]*60/ls,1),round(OC[k]*60/os_,1)) for k in set(LC)|set(OC) if k not in LD and LC[k]*60/ls+OC[k]*60/os_>1})
