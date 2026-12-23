"""fit.py: how often a rule's enemy is the one the dealers of both logs strike with single-target abilities (3+ alive); the rule keeps its target like Pick"""
import pickle,collections as C,itertools,sys
A=pickle.load(open('picks2.pkl','rb'))
SEED={241808:(122700,0),241809:(37504,0),241813:(87965,17949),241814:(49563,0),241816:(78086,55000),241869:(199463,74598),241872:(95172,0),241874:(72013,1395),241876:(99283,60603),241911:(100943,154286),
 245139:(28319,0),245143:(172222,0),245145:(117140,0),245146:(178794,180103),245190:(92960,0),245855:(163490,153689),250478:(104463,480000)}
CAST={241814,241872,245139}; HEAL={241814}; SUMM={245855,245143}
P0=dict(sec=.08,tank=.3,focus=5.,hold=1.5,caster=.08,over=.16,healk=1.,exp=2.,summ=1,ncast=99,ends=1,base=0.)
def cost(e,m,most,p,over):
    t,o=SEED.get(e,(80000,5000)); return (o+p['tank']*t)/1.2e6+p['sec']*(m/most)**p['exp']+((p['over'] if over else p['caster']) if e in CAST else 0)
def worth(al,p):
    most=max(v[1] for v in al.values()); nc=sum(1 for v in al.values() if v[0] in CAST); over=nc>=p['ncast']
    c={h:cost(v[0],v[1],most,p,over) for h,v in al.items()}; tot=sum(c.values())
    H=sum(v[2] for v in al.values())
    for h,v in al.items():
        if v[0] in HEAL: c[h]+=p['healk']*.2/29*(.26 if over else .13)*H/(3e6 if H>3e8 else 2.3e6)*tot
    T=sum(c.values()); return {h:p['focus']*c[h]+T for h in al}
def pick(al,held,p):
    w=worth(al,p); 
    if p['ends'] and any(v[0]==250478 for v in al.values()): w={h:(x if al[h][0]==250478 else 0) for h,x in w.items()}
    if p['summ']:
        S=SUMM if p['summ']==1 else {245855}
        if any(v[0] in S for v in al.values()): w={h:(x if al[h][0] in S else 0) for h,x in w.items()}
    b=max(w,key=w.get); return held if held in w and w[b]<=w[held]*p['hold'] else b
def score(k,p,dealers=True):
    n=o=0; held=None; last=-99; by=C.Counter(); en=C.Counter()
    for (_,q,sp,t,g,al) in A[k]:
        if t-last>10: held=None
        held=pick(al,held,p); last=t
        if dealers and q=='Blood': continue
        if g not in al: continue
        n+=1; o+=g==held; en[al[held][0]]+=1; by[al[g][0]]+=1
    return o/n,n,en,by
if __name__=='__main__':
    for nm,ch in [('now',{}),('health only',dict(summ=0,ends=0,sec=1.)),('Totemcaller plain',dict(summ=2)),('over at 3 casters',dict(ncast=3)),('over at 3, Totemcaller plain',dict(ncast=3,summ=2)),('caster 0',dict(summ=2,caster=0.)),('caster .04',dict(summ=2,caster=.04)),('sec .04',dict(summ=2,sec=.04)),('sec .12',dict(summ=2,sec=.12)),('sec .2',dict(summ=2,sec=.2)),('sec .3',dict(summ=2,sec=.3)),('hold 1.2',dict(summ=2,hold=1.2)),('hold 1.0',dict(summ=2,hold=1.)),('hold 1.1 sec .12',dict(summ=2,hold=1.1,sec=.12)),('exp1',dict(summ=2,exp=1.)),('exp1 .16',dict(summ=2,exp=1.,sec=.16)),('exp3',dict(summ=2,exp=3.)),('heal 0',dict(summ=2,healk=0)),('heal2',dict(summ=2,healk=2.))]:
        p={**P0,**ch}; r=[score(k,p) for k in('26968381','22980036')]; print('%-28s'%nm,' '.join('%.3f'%x[0] for x in r), r[0][2].most_common(8) if nm in('now','Totemcaller plain') else '')
    for k in('26968381','22980036'): print(k,score(k,P0)[3].most_common(12))
