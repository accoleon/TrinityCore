"""hsim.py ROWS.dsl[:old|:boss] ... [--seeds N] [--factor F]: the recorded Hoardmonger pulls replayed with the healer's casts chosen by the rows of a .dsl file.
On top of ../i1903fs/sim.py: mana (costs of the log, a constant gain), the healer's recorded walks (no cast-time spell in them), its raid cooldowns at their
recorded times, Spoiled Supplies projected on every member as the mean share, spell amounts measured on these pulls (calib.py), no cheat death."""
import sys,pickle,statistics as st,collections,bisect,random
import simbase as B
B.RD='/home/accoleon/wowmidnight/stacks/active/i1903jv/tree/contrib/bots/rotations/'
B.KNOWS-={108280,98008}
B.SELF.update(self_mana_pct='S.mp()',mana_budget_pct='S.budget()',encounter_in_progress='True',boss_fight='True')
AMP=1.12
COST={1064:10700,8004:5950,61295:3800,444995:16250,5394:4500,73685:2000,51505:1250,188196:500,470411:750,383013:1250,77130:6500,79206:7050,108280:2800,98008:5500,188443:1500}
GAIN=2750.; MAXM=283920.
CASTT={1064,8004,188443,188196,51505}
class H(B.Sim):
    BUD='old'
    def __init__(S,g,rows,**k):
        super().__init__(g,rows,**k); S.mana=g['mana0']; S.m0=S.mana; S.spent=0; S.mt=0; S.cds=list(g['cds']); S.hist=[]
        S.f3={}
        th=sorted(t for m in g['lossid'] for t,a,s in g['lossid'][m] if s==1234734); S.waves=[]
        for t in th:
            if not S.waves or t-S.waves[-1]>1.0: S.waves.append(t)
        S.nt={m:([x[0] for x in g['lossid'][m] if x[2]!=1234734],[0]) for m in S.role}
        for m in S.role:
            for x in g['lossid'][m]:
                if x[2]!=1234734: S.nt[m][1].append(S.nt[m][1][-1]+x[1]*S.f)
    guard=property(lambda S:S.role)          # everyone is 'in' it: no cheat death
    def mp(S): return 100*S.mana/MAXM
    def budget(S):
        if S.now<6: return 999
        sp=S.spent/S.now; left=30. if S.BUD=='old' else max(1.,260.-S.now)
        need=sp*left
        return 999 if need<=1 else min(999,100*(S.mana+GAIN*left)/need)
    def between(S,m,a,b):
        t,c=S.nt[m]; v=c[bisect.bisect_right(t,b)]-c[bisect.bisect_right(t,a)]
        w=bisect.bisect_right(S.waves,b)-bisect.bisect_right(S.waves,a)
        return v+w*(.36 if S.role[m]!='t' else .22)*.55*S.max[m]*S.f
    def partyhit(S,p):
        for t,sz in S.g['phit']:
            if t<=S.now<t+10: return 0
            if S.now<t<S.now+6: return int((t-S.now)*1000)
        return -1
    def ready(S,s):
        if S.mana<COST.get(s,0): return False
        if S.moving and s in CASTT and not S.aura(79206) and not S.aura(378081): return False
        return super().ready(s)
    def pay(S,s):
        c=COST.get(s,0)
        if s in(1064,8004) and S.aura(378081): c=0
        S.mana-=c; S.spent+=c
    def cast(S,sp,T): S.pay(sp); return super().cast(sp,T)
    def heal(S,m,amt,sp,crit=True):
        # amounts measured here in place of the trash ones
        mi=S.mast(m); k=S.sc; S.sc=1.
        A={77472:126+145*mi,61295:62+70*mi,73685:117+62*mi,114942:77+65*mi,1268684:89+60*mi,52042:7.1+3*mi,1267745:14.2+9*mi,73921:7.8+7*mi,462425:34+30*mi,382311:56+65*mi,379:12.5+35*mi,382024:4+2.7*mi,61296:5.2+4.5*mi}
        if sp in A: amt=A[sp]*1e3*k
        return super().heal(m,amt,sp,crit)
    sc=1.
    def spend(S):
        k=super().spend(); S.sc=k; return k
    def chain(S,T,k,sp=1064):
        v=[m for m in S.role if S.up(m) and m!=T]; v.sort(key=S.hpp); L=([T] if S.up(T) else [])+v[:4]
        S.sc=1.
        for i,m in enumerate(L): S.heal(m,(65+45*S.mast(m))*.7**i*1e3*k,sp); S.ma[m][207400]=S.now+10
    def choose(S):
        S.mana=min(MAXM,S.mana+GAIN*(S.now-S.mt)); S.mt=S.now
        if S.cds and S.cds[0][0]<=S.now:
            t,s=S.cds.pop(0); S.pay(s); return s,S.h
        return super().choose()
    def tick(S,t):
        mv=any(a<=t<b for a,b in S.g['walks'])
        if mv and not S.moving and S.pend and not S.aura(79206) and S.pend[1] in CASTT and S.pend[0]-t>.15: S.pend=None
        S.moving=mv
        S.hist.append((t,S.mana,min(S.hpp(m) if S.up(m) else 0 for m in S.role)))
src=open(B.__file__).read()
# the run loop of the base with a hook at the head of each step and Ancestral Vigor counted against the recorded health scale
import inspect
code=inspect.getsource(B.Sim.run).replace("if S.ma[m].get(207400,0)>t: a*=.91","if not S.ma[m].get(207400,0)>t: a*=1.1").replace("a*=.9\n","pass\n").replace("S.now=t; S._lk.clear();","S.now=t; S._lk.clear(); S.tick(t);")
import textwrap; ns={}; exec(textwrap.dedent(code),B.__dict__,ns); H.run=ns['run']
def job(a):
    p,bud,seeds,fac=a; H.BUD=bud; rows=B.Rows(p); G=pickle.load(open('hoard.pkl','rb')); out=[]
    for gi,g in enumerate(G):
        for sd in range(seeds):
            s=H(g,rows,seed=sd,factor=fac,opt={"amp":AMP}); s.run()
            d=min(s.dead.items(),key=lambda x:x[1]) if s.dead else None
            cyc=[min([h for t,m,h in s.hist if lo<=t<hi] or [101]) for lo,hi in((0,110),(110,190),(190,300))]
            mana=[next((m for t,m,h in s.hist if t>=x),None) for x in(60,120,180,205,240)]
            end=s.hist[-1][0]; mc=[]
            hc=[0]*7; ec=[0]*7
            for x in range(len(s.bys)):
                k=int((x-30.3)//40.1)+1 if x>=30 else 0
                if k<7: ec[k]+=s.bys[x][0]/40.1e3; hc[k]+=(s.bys[x][1]-s.bys[x][0])/40.1e3
            out.append((gi,sd,d,cyc,mana,dict(s.cnt),end,ec,hc,g['n']))
    return p+':'+bud,out
def show(l,out,ref=None):
    n=len(out); de=[o for o in out if o[2]]
    f=lambda v:round(st.mean(v),1) if v else None
    print(f"{l.split('/')[-1]:34} dies {len(de)/n:.3f} (at 0-110 {sum(o[2][1]<110 for o in de)/n:.3f}, 110-190 {sum(110<=o[2][1]<190 for o in de)/n:.3f}, 190+ {sum(o[2][1]>=190 for o in de)/n:.3f}) healer first {sum(o[2][0]=='Kuko' for o in de)/n:.3f} | mean lowest {[f([o[3][k] for o in out if o[3][k]<=100]) for k in range(3)]} | mana at 60 120 180 205 240: {[round(st.mean([o[4][k] for o in out if o[4][k] is not None])/1e3) if any(o[4][k] is not None for o in out) else None for k in range(5)]} | casts/min CH {sum(o[5].get(1064,0) for o in out)*60/sum(o[6] for o in out):.1f} HW {sum(o[5].get(8004,0) for o in out)*60/sum(o[6] for o in out):.1f} RT {sum(o[5].get(61295,0) for o in out)*60/sum(o[6] for o in out):.1f} HST {sum(o[5].get(5394,0) for o in out)*60/sum(o[6] for o in out):.1f} Surg {sum(o[5].get(444995,0) for o in out)*60/sum(o[6] for o in out):.1f} dmg {sum(o[5].get(x,0) for o in out for x in(51505,188196,470411))*60/sum(o[6] for o in out):.1f}")
    if '-v' in sys.argv: print('      eff/s by cycle',[round(st.mean([o[7][k] for o in out if o[6]>30+40*k]) ) for k in range(6)],'over',[round(st.mean([o[8][k] for o in out if o[6]>30+40*k])) for k in range(6)])
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor
    a=[x for x in sys.argv[1:] if not x.startswith('-')]; seeds=20; fac=1.
    if '--seeds' in sys.argv: seeds=int(sys.argv[sys.argv.index('--seeds')+1]); a.remove(str(seeds))
    if '--factor' in sys.argv: q=sys.argv[sys.argv.index('--factor')+1]; fac=float(q); a.remove(q)
    with ProcessPoolExecutor(5) as ex:
        for l,o in ex.map(job,[((x.split(':')+['old'])[0],(x.split(':')+['old'])[1],seeds,fac) for x in a]): show(l,o)
