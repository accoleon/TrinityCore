"""lives.py [HEADER...]: over every recorded trash fight of the eight keys (i1903nl's fights.py pickle), each creature's life from the stand (or its arrival) to its death against the projected one by the given
BotGatherProjection.h (default: the base's copy and the tree's): median of recorded over projected by entry, by its rank in health, and by the number of creatures. Needs the pickles in WORK/nl."""
import sys, ctypes, subprocess, collections as C, statistics as S, math, os
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/'; sys.path.insert(0,W+'nl/r'); import replay as R
T=str(R.SRC); H=sys.argv[1:] or [W+'nl/base.h',T+'/BotGatherProjection.h']; D=ctypes.c_double
def FOCUS(s):
    import re
    if 'PACK' in os.environ: s=re.sub(r'PACK_FOCUS = [\d.]+','PACK_FOCUS = '+os.environ['PACK'],s); s=re.sub(r'PACK_FOCUS_MAX = [\d.]+','PACK_FOCUS_MAX = '+os.environ.get('CAP','0.4'),s)
    return s
def lib(h,i):
    d=f'{W}nl/lives{i}'; os.makedirs(d,exist_ok=True)
    for x in('BotGatherCasts.h','BotEnrageRules.h'): open(f'{d}/{x}','w').write(open(f'{T}/{x}').read())
    open(d+'/Define.h','w').write('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n'); open(d+'/BotGatherProjection.h','w').write(FOCUS(open(h).read()))
    h=open(h).read(); subprocess.run(['g++',*(['-DSHIELD'] if 'struct Shield' in h else []),'-std=c++20','-O2','-shared','-fPIC','-I'+d,__file__.replace('.py','.cpp'),'-o',d+'/l.so'],check=True); l=ctypes.CDLL(d+'/l.so'); l.lives.restype=D; return l
NAME={241808:'Territorial Matriarch',241809:'Curious Yearling',241813:'Thornclaw Gatherer',241814:'Earthwhisper Tender',241816:'Keen-Eyed Striker',241869:'Avatar of Determination',241872:'Frigid Mauler',241874:'Frostfang',241876:'Glacial Revenant',241911:'Terra Rumbler',245139:'Stormbound Mystic',245143:'Ruthless Totemcaller',245145:'Bonded Beasttamer',245146:'Grizzled Warbringer',245190:'Loyal Saberfang',245855:'Spirit of Hunger'}
for i,h in enumerate(H):
    l=lib(h,i); E=C.defaultdict(list); K=C.defaultdict(list); N=C.defaultdict(list); kill=[]; err=[]
    for f in R.F:
        if not R.usable(f) or f['deaths'] or f['o']['outcome']!='kill': continue
        k=R.mult(f['level'])/R.mult(24); d=f['d']; X=[]; end=f['o']['fight_s']
        for a,b,e,dealt,dead in f['life'].values():
            if e in R.SEED and b>0 and a<end and dead and e!=R.SQUALL: X.append((dealt if a<0 else max(dealt,.8*(R.HP.get((False,e)) or 25e6)*k),e,R.SEED[e][0]*k,R.SEED[e][1]*k,max(0.0,a),float(a<0),b))
        if len(X)<3: continue
        arr=[x[4] for x in X if not x[5]]; draw=max(13.0,max(arr)+4) if arr and not d['beside'] else 0.0
        t=[y for x in X for y in x[:6]]; o=(D*len(X))(); p=[draw,d['d1'],d['aoe_exp'],float(d['lust']),.5,d['burst_ready'],0,0,k]; a=lambda v:(D*len(v))(*v); l.lives(len(X),a(t),a(p),o); rank=sorted(range(len(X)),key=lambda j:-X[j][0])
        for j,x in enumerate(X):
            s=max(x[4],0 if x[5] else draw*.6); pr=max(1,min(o[j],400)-s); re=max(1,x[6]-s); E[x[1]].append(re/pr); N[min(len(X),13)//3*3].append(re/pr); r=rank.index(j); K['most' if r==0 else 'second and third' if r<3 else 'upper half' if r<len(X)/2 else 'lower half'].append(re/pr); err.append(abs(math.log(re/pr)))
        kill.append(max(x[6] for x in X)/max(o))
    q=lambda v:'%.2f [%.2f-%.2f] n %d'%(S.median(v),*(S.quantiles(v,n=4)[z] for z in(0,2)),len(v))
    print('==',h.split('/')[-2]+'/'+h.split('/')[-1],'fights',len(kill),'| recorded over projected: the fight',q(kill),'| off by a factor (median) %.2f'%math.exp(S.median(err)))
    print('  by health:',' | '.join(f'{a} {q(v)}' for a,v in K.items())); print('  by creatures:',' | '.join(f'{a}+ {q(v)}' for a,v in sorted(N.items())))
    for e,v in sorted(E.items()):
        if len(v)>5: print('   ',NAME.get(e,e),q(v))
