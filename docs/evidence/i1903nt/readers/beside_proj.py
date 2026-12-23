"""beside_proj.py TREE PICKLES PARTIES WORKDIR: the pulls refused beside a fight for their distance alone, through the tree's BotGatherProjection.h with the model of the last recorded decision.
apart = the fight as it stood at the refusal, then the pull alone; joined = both, the pull arriving after the walk there and back. Chances of a member's death, projected."""
import sys,re,math,ctypes,subprocess,statistics as st,collections as C
from pathlib import Path
import mj,refused_cases,ref
ref.KY=sys.argv[1]+'/docs/evidence/i1903ky'
TREE=Path(sys.argv[1]);SRC=TREE/'src/server/game/Bots';D=ctypes.c_double;ns={}
src=(TREE/'docs/evidence/i1903nl/readers/replay.py').read_text().split('\n')
exec('\n'.join(l for l in src if l.startswith(('SEED =','KIT =','HEALER =','NEW =')) or l.startswith('        245139')),ns)
SEED=dict(ns['SEED']);SEED.update(ns['NEW'].get('SEED',{}))
d=Path(sys.argv[4]);d.mkdir(exist_ok=True)
for h in SRC.glob('Bot*.h'):
    if h.name in('BotGatherCasts.h','BotEnrageRules.h','BotGatherProjection.h'): (d/h.name).write_text(h.read_text())
(d/'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n')
s=(TREE/'docs/evidence/i1903np/readers/replay/project.cpp').read_text(); s=re.sub(r'#ifdef KIT\nextern "C" void constants.*?#endif\n','',s,flags=re.S); (d/'p.cpp').write_text(s)
subprocess.run(['g++','-std=c++20','-O2','-shared','-fPIC','-DKIT','-DSHIELD',f'-I{d}',str(d/'p.cpp'),'-o',str(d/'p.so')],check=True);L=ctypes.CDLL(str(d/'p.so'));L.project.restype=D
mult=lambda k:1.07**max(min(k,10)-1,0)*1.1**max(k-10,0)
Q=list(mj.load(sys.argv[2],sys.argv[3].split(',')));way=ref.way()
dealt=C.defaultdict(float);ent={};killed={}
sp_ent={}
for P in Q:
    for e in P['ev']:
        x=e[4]
        if e[2:4]==('damage','done') and x.get('target_entry'):
            k=(P['s'],x['target_guid']);dealt[k]+=x['amount'];ent[k]=x['target_entry']
            if x.get('killed'): killed[k]=e[0]
        if e[2:4]==('pull','engaged') and x.get('spawn_id'): sp_ent[x['spawn_id']]=x['entry']
h=C.defaultdict(list)
for k in killed: h[ent[k]].append(dealt[k])
HP={e:st.median(v) for e,v in h.items()}
def chance(M,T,draw,burst):
    k=mult(20)/mult(24);T=sorted(T,key=lambda x:x[4]); t=[y for x in T for y in (x[0],x[1],x[2]*k,x[3]*k,x[4],x[5])]
    p=[draw,M['d1'],M['aoe_exp'],0.,.5,burst,M['party_heal'],burst,k]
    b=[1.,1.45e6,M['tank_reach'],1.,M['tank_heal_taken'],M['tank_heal_dealt'],M['tank_heal_health'],M['tank_spread'],0.]
    for _ in range(4): b+=[0.,1.05e6,M['other_reach']/4,M['other_own'],0,0,0,M['other_spread'],0]
    o=(D*5)();a=lambda v:(D*len(v))(*v); c=L.project(len(T),a(t),5,a(b),a(p),o); return c,o[2]
sums=C.defaultdict(C.Counter)
print('key pull | at s | yd | creatures fighting + brought | apart: fight, pull | joined | added | killed after s apart, joined | seconds')
for s,pull,at,yd,fight_left,got,cr in refused_cases.cases(Q):
    P=next(p for p in Q if p['s']==s); M=[e[4] for e in P['ev'] if e[2:4]==('pull','capacity') and e[4].get('result')=='decide' and e[0]<=at+1 and 'd1' in e[4]][-1]
    seen=C.defaultdict(list)
    for e in P['ev']:
        if e[2:4]==('damage','done') and e[4].get('target_entry') and at-10<=e[0]<=at+12: seen[e[4]['target_guid']].append(e[0])
    before=C.Counter()
    for e in P['ev']:
        if e[2:4]==('damage','done') and e[4].get('target_guid') in seen and e[0]<=at: before[e[4]['target_guid']]+=e[4]['amount']
    fight=[]
    for g,t in seen.items():
        en=ent[(s,g)]
        if en not in SEED or min(t)>at or killed.get((s,g),9e9)<=at: continue
        fight.append((max(1e5,dealt[(s,g)]-before[g]),en,*SEED[en],0.,1.))
    ents=[sp_ent[x] for x,r in way.items() if r==pull and x in sp_ent and sp_ent[x] in SEED]
    new=lambda t0:[(HP.get(e,2.5e7),e,*SEED[e],t0,0.) for e in ents]
    trip=2*yd/7; a=chance(M,fight,0,0.) if fight else (0,0); b=chance(M,new(8.),13.,0.); j=chance(M,fight+new(trip),0.,0.)
    ap=1-(1-a[0])*(1-b[0]); add=j[0]-ap; lim=150 if yd<=150 else 175
    for l in(150,175):
        if yd<=l: sums[l]['added']+=add;sums[l]['s']+=got;sums[l]['n']+=1;sums[l]['over']+=j[0]>.20;sums[l]['added_fit']+=add if j[0]<=.20 else 0;sums[l]['s_fit']+=got if j[0]<=.20 else 0
    print(f"{s} {pull} | {at} | {yd} | {len(fight)}+{len(ents)} | {a[0]:.2f} {b[0]:.2f} | {j[0]:.2f} | {add:+.2f} | {a[1]:.0f}+{b[1]:.0f}, {j[1]:.0f} | {got}")
for l,v in sums.items(): print(l,{k:round(x,2) for k,x in v.items()},'over 4 keys; a key: s',round(v['s']/4),'fit s',round(v['s_fit']/4),'added deaths (fit)',round(v['added_fit']/4,3))
