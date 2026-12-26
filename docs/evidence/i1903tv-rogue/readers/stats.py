"""stats.py: state of the Rogue when the first burst step at a stand or boss is due: logs against ours. Logs: at the first Shadow Dance or Goremaw's Bite after the anchor."""
from ourrogue import *
import statistics as st
FIN={'Black Powder','Eviscerate','Coup de Grace','Secret Technique'};GEN={'Backstab','Shadowstrike','Shuriken Storm','Shuriken Toss','Shiv',"Goremaw's Bite"}
KEY=["Goremaw's Bite",'Shadow Blades','Shadow Dance','Secret Technique']
def line(S,t0):
    R=rows(S,t0);pre=[r for r in R if -12<=r[0]<0]
    f={k:next((round(r[0],1) for r in R if r[1]==k and r[0]>=0),None) for k in KEY}
    big=min((v for v in(f["Goremaw's Bite"],f['Shadow Dance']) if v is not None),default=None)
    b=[r for r in R if big is not None and r[0]<=big][-1:] 
    wait=[r for r in R if big is not None and big-8<=r[0]<big]
    return dict(gen=sum(r[1] in GEN for r in pre),fin=sum(r[1] in FIN for r in pre),f=f,big=big,anc='AncientReady' in b[0][7] if b else None,st=b[0][7][0] if b else None,en=b[0][3][0] if b and b[0][3] else None,fin8=sum(r[1] in FIN for r in wait),gen8=sum(r[1] in GEN for r in wait),step=[round(r[0],1) for r in R if r[1]=='Shadowstep' and -4<r[0]<4])
if __name__=='__main__':
    P=[]
    for run in RUNS:
        S=load(run)
        for t0,n in anchors(S): P.append(('log',run,n,line(S,t0),S,t0))
    for a in sys.argv[1:]:
        nm,db=a.split('=')
        for S in oload(db):
            for t0,n in oanchors(S): P.append((nm,S['run'],n,line(S,t0),S,t0))
    for n in list(BOSS.values())+['Ridge']:
        for side in ['log']+[a.split('=')[0] for a in sys.argv[1:]]:
            L=[p[3] for p in P if p[0]==side and p[2]==n]
            if not L: continue
            m=lambda k:(lambda v:f'{st.median(v):.1f}' if v else '-')([x[k] for x in L if x[k] is not None])
            fk=lambda k:(lambda v:f'{st.median(v):.1f} ({len(v)})' if v else '-')([x['f'][k] for x in L if x['f'][k] is not None])
            print(f"{n:20} {side:4} n {len(L):2} | in the 12 s before: builders {m('gen')} finishers {m('fin')} | 8 s before the first of them: builders {m('gen8')} finishers {m('fin8')} | Ancient Arts ready there {sum(bool(x['anc']) for x in L)} | energy {m('en')} | "+' '.join(f"{k} {fk(k)}" for k in KEY)+f" | Shadowstep {sum(bool(x['step']) for x in L)}")
