import sys,json,collections as C,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers'); import mj,keys
H=json.load(open('refheal.json')); RF=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903mj/ref.json'))
rf=keys.spans([x[0] for x in RF["done"]]+[x[0] for x in RF["taken"] if x[2]]); S=sum(b-a for a,b in rf)
r=C.defaultdict(list)
for x in H['absorb']:
    if x[1]=='Holy': r[x[3]].append((x[4],x[2]))
q=C.defaultdict(list); T=0; tgt=C.defaultdict(C.Counter)
o=[]
for P in mj.load('p'):
    if P['s'][0]=='c': continue
    b=keys.build(P); s=sum(b-a for a,b in b['fights']); T+=s; g=next(k for k,v in P['mem'].items() if v=='Holy')
    for e in P['ev']:
        if e[2]=='damage' and e[3]=='taken':
            for p in e[4].get('absorbs','').split(','):
                if ':' in p: a,v=p.split(':'); q[int(a)].append(int(v)); tgt[int(a)][P['mem'][e[1]]]+=1
    o+=[(P['s'],round(e[0]),e[4]['target'][:4],round(e[4]['now_pct']),round(e[4]['projected_pct'])) for e in P['ev'] if e[1]==g and e[2]=='heal' and e[3]=='cast' and e[4]['spell']==633]
    aw=C.Counter((e[2],e[3]) for e in P['ev'] if e[1]==g and e[4].get('spell')==31884)
    ct=[round(e[0]) for e in P['ev'] if e[1]==g and e[2]=='cooldown' and e[3]=='cast' and e[4].get('spell')==31884]
    print(P['s'],'fight s',round(s),dict(aw)); print('  casts',ct); print('  reserve',[(round(e[0]),e[4]['why'],e[4].get('eta_ms')) for e in P['ev'] if e[1]==g and e[2]=='cooldown' and e[3]=='reserve' and e[4].get('spell')==31884])
    print('  verified',[round(e[0]) for e in P['ev'] if e[1]==g and e[2]=='rotation' and e[3]=='cast_verified' and e[4].get('spell')==31884])
print('log AW',[round(x[0]) for x in RF['casts'] if x[2]==31884])
for k in (414019,1245369,1241866,432607,1277443,1239002,157128):
    a=[v for v,_ in r[k]]; b=q[k]; f=lambda v,s:'%5.1f/min median %6.1fk p90 %6.1fk'%(len(v)/s*60,st.median(v)/1e3,sorted(v)[int(.9*len(v))]/1e3) if v else '-'
    print(k,f(a,S),dict(C.Counter(w for _,w in r[k])),'|',f(b,T),dict(tgt[k]))
print('LoH log',[(round(x[0]),x[2],x[4],x[5],round(100*(x[8]-x[4])/x[9])) for x in H['heal'] if x[3]==633])
print('LoH ours',len(o),o)
