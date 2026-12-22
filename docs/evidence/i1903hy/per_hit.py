"""non-critical damage a hit and crit share per ability, and the swing interval, boss only"""
import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
import statistics as st
c,pulls=ours(sys.argv[1],[4,5]); R,RL=reference("26582959"); sp=mpc.Spells(); lo,hi=float(sys.argv[2]),float(sys.argv[3])
rd=[e for e in R["Feral"][0] if lo<=e[0]<=hi]; od=[]; gaps=[]
for k,t,m,o,run in pulls:
    g=next(x for x,y in m.items() if y=="Feral"); d=events(c,run,g,o,o+min(t,hi)*1e3)[0]; d=[e for e in d if e[0]>=lo]; od+=d
    w=[e[0] for e in d if not e[1] and not e[3]]; gaps+=[b-a for a,b in zip(w,w[1:]) if .3<b-a]
w=[e[0] for e in rd if not e[1] and not e[3]]; rg=[b-a for a,b in zip(w,w[1:]) if .3<b-a]
print("swing gap median ours",st.median(gaps),st.quantiles(gaps,n=10),"ref",st.median(rg),st.quantiles(rg,n=10))
for s in sorted({e[1] for e in rd}|{e[1] for e in od}, key=lambda s:-sum(e[2] for e in rd if e[1]==s)):
    o=[e[2] for e in od if e[1]==s and not e[4]]; r=[e[2] for e in rd if e[1]==s and not e[4]]; 
    oc=[e[2] for e in od if e[1]==s and e[4]]; rc=[e[2] for e in rd if e[1]==s and e[4]]
    q=lambda x: [round(v/1e3,1) for v in st.quantiles(x,n=4)] if len(x)>3 else [round(v/1e3,1) for v in x]
    print(s,(sp.name(s) if s else "melee")[:24],"ours",q(o),"mean %.1f"%(st.mean(o)/1e3 if o else 0),"n",len(o),"crit%% %.0f x%.2f"%(100*len(oc)/max(1,len(oc)+len(o)),(st.mean(oc)/st.mean(o)) if oc and o else 0),"| ref",q(r),"mean %.1f"%(st.mean(r)/1e3 if r else 0),"n",len(r),"crit%% %.0f x%.2f"%(100*len(rc)/max(1,len(rc)+len(r)),(st.mean(rc)/st.mean(r)) if rc and r else 0))
