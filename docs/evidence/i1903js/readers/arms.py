"""arms.py DIR DB:RUN SUFFIX..: per member, casts a minute and damage a cast by spell in Nanea's first fight, ours; REF rows from the reference beside"""
import sys,pickle
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ix/work/pk/ref.pkl','rb')); a0,b0=1301.3,1397.6
MAP=dict(Viad='Brew',Kuko='Resto',Tufl='Feral',Tret='Arms',Saed='Outlaw')
rc=C.defaultdict(C.Counter)
for t,m,sp in R['casts']:
    if a0<=t<=b0: rc[m][sp]+=1
oc=C.defaultdict(C.Counter); S=C.Counter(); od=C.defaultdict(C.Counter)
for s in sys.argv[2:]:
    P=party(s)
    if not P: continue
    Q=rows(P,['damage','rotation','death']); z=[t for t,m,f,ty,d,x,y in Q if f=='damage' and d.get('target_entry')==244889 and ty=='done']; a=z[0]; b=a
    for t in z:
        if t-b>25: break
        b=t
    dead={}
    for t,m,f,ty,d,x,y in Q:
        if f=='death' and ty=='died' and a<=t<=b and m not in dead: dead[m]=t
    for m in MAP: S[m]+=dead.get(m,b)-a
    for t,m,f,ty,d,x,y in Q:
        if a<=t<=dead.get(m,b):
            if f=='rotation' and ty=='cast_verified': oc[m][d['spell']]+=1
            if f=='damage' and ty=='done' and d.get('target_entry'): od[m][d['spell']]+=d['amount']
for m,k in MAP.items():
    if m=='Kuko': continue
    ks=sorted(set(rc[k])|set(oc[m]),key=lambda x:-max(rc[k][x]/(b0-a0),oc[m][x]/max(1,S[m])))[:16]
    print(m,k,f'{S[m]:.0f} s ours |',' '.join(f"{x}: {60*rc[k][x]/(b0-a0):.1f}/{60*oc[m][x]/S[m]:.1f}" for x in ks)); print('    damage k/s ours',' '.join(f'{x}:{v/S[m]/1e3:.0f}' for x,v in od[m].most_common(12)))
