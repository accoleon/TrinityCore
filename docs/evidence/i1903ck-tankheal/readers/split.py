"""gap split by ability: casts x targets x noncritical hit x critical share, first N s from the stand. args: spec ref secs before dbs..."""
import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
import statistics as S, math
from collections import defaultdict
spec,refid,secs=A[0],A[1],float(A[2]); dbs=A[3].split(','); gs=[int(x) for x in A[4].split(',')]
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); r=m.resolve_ref(refid,wc); sp=m.Spells(r.master()[1])
a=[k for k,v in r.players().items() if v['spec']==spec][0]
STAND={'26968381':{1:35,2:132,3:540}}.get(refid) or {i+1:g['stand'] if isinstance(g,dict) else g for i,g in enumerate(m.ref_gathers(r,8))}
if not isinstance(list(STAND.values())[0],(int,float)): print(STAND); sys.exit()
CP={50842:'boil',49998:'ds',433895:'vs',206930:'hs',460501:'hs',228645:'hs',434144:'vs',434246:'',434574:'',415091:'sotr',447258:'sotr',414448:'sotr',433808:'sotr',1241413:'how',275773:'judg',25912:'hs'}
def agg(d,c,n):
    T=defaultdict(lambda:[0,0,0,0,0.0,set()])  # hits,crits,amount,nc amount,casts
    for t,s,am,pet,cr,tg in d:
        k=(1 if pet else 0,sp.name(s)); x=T[k]; x[0]+=1; x[1]+=bool(cr); x[2]+=am; x[3]+=0 if cr else am; x[5].add(tg)
    C=defaultdict(int)
    for t,s in c: C[sp.name(s)]+=1
    return T,C
for g in gs:
    st=STAND[g]
    rd=[d for d in m.ref_player_damage(r,st,st+secs)[a]]
    rc=[(t,s) for t,s,*_ in m.ref_player_casts(r,st,st+secs)[a]]
    od=[];oc=[];per=[];n=0;tps=[]
    for db in dbs:
        o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
        for P in o.parties(24):
            gd=[k for k,v in P.members.items() if v['spec']==spec][0]
            ch=[x['stand'] for c,x in P.chains().items() if x['stand'] and x['pack']>=8]
            if len(ch)<g: continue
            lo=ch[g-1]; hi=lo+secs*1000
            rows=[(t,s or 0,am or 0,src or 0,fl&2,tg) for t,s,am,src,fl,tg in o.q('select t,spell,amount+absorbed,source,flags,target from damage_done where guid=? and run_id=? and t between ? and ? and target is not null',gd,P.run,lo,hi)]
            cs=[(t,s) for t,s,*_ in m.dedupe_casts(m.our_casts(P,gd,lo,hi,m.ALL_SOURCES))]
            od+=rows; oc+=cs; n+=1; per.append((db[-2:]+P.suffix,round(sum(x[2] for x in rows)/1e6,1)))
    RT,RC=agg(rd,rc,1); OT,OC=agg(od,oc,n)
    tr=sum(x[2] for x in RT.values())/1e6; to=sum(x[2] for x in OT.values())/1e6/n
    tp=lambda d,kn: S.mean([len(v) for v in kn.values()]) if kn else 0
    print(f'\n## {spec} gather {g}, {secs:.0f} s from the stand: log {tr:.1f} M, ours {to:.1f} M (n={n}) {sorted(per)}')
    print(f"{'ability':28s} {'logM':>6s} {'ourM':>6s} {'gap':>6s} | {'hits':>5s} {'ours':>6s} | {'casts':>5s} {'ours':>5s} | {'nc/hit':>7s} {'ours':>7s} {'ratio':>5s} | {'crit':>4s} {'ours':>4s}")
    ks=sorted(set(RT)|set(OT),key=lambda k:-abs((RT[k][2] if k in RT else 0)-(OT[k][2]/n if k in OT else 0)))
    for k in ks[:26]:
        x=RT.get(k,[0]*6); y=OT.get(k,[0]*6)
        nx=x[3]/(x[0]-x[1]) if x[0]>x[1] else 0; ny=y[3]/(y[0]-y[1]) if y[0]>y[1] else 0
        print(f"{('pet ' if k[0] else '')+k[1]:28.28s} {x[2]/1e6:6.2f} {y[2]/1e6/n:6.2f} {(x[2]-y[2]/n)/1e6:6.2f} | {x[0]:5d} {y[0]/n:6.1f} | {RC.get(k[1],0):5d} {OC.get(k[1],0)/n:5.1f} | {nx/1e3:7.1f} {ny/1e3:7.1f} {ny/nx if nx else 0:5.2f} | {100*x[1]/x[0] if x[0] else 0:4.0f} {100*y[1]/y[0] if y[0] else 0:4.0f}")
    # shapley-free log split over abilities present on both sides
    H=C=N=0
    for k in ks:
        if k in RT and k in OT and OT[k][2] and RT[k][2]:
            x=RT[k];y=OT[k]; R=x[2];O=y[2]/n; w=(R-O)/math.log(R/O) if R!=O else R
            h=math.log(x[0]/(y[0]/n)); N+=w*h; H+=w*(math.log(R/O)-h)
    print(f'gap {tr-to:.1f} M = number of hits {N/1e6:.1f} + size of a hit {H/1e6:.1f} + one-sided {tr-to-N/1e6-H/1e6:.1f}')
