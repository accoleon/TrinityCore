"""secret.py SET...: Secret Technique of the Subtlety Rogues by its damage stamps: seconds from the Avatar's first blow, gaps; finishers (Black Powder, Eviscerate stamps) between two; ours: Shadow Dance by its aura, what the rotation refused it for."""
import sys
from ev import *
L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[1:] for S in base.keys(d)]
def bursts(t,g=3):
    o=[]
    for x in sorted(t):
        if not o or x-o[-1][1]>g: o.append([x,x])
        o[-1][1]=x
    return [a for a,b in o]
G=C.defaultdict(list);N=C.defaultdict(list);W=C.Counter();DG=C.defaultdict(list);FN=C.defaultdict(list)
for name,S in L+O:
    lab='logs' if name.startswith('log') else 'ours';lo,hi,end=fight(S);nm=lambda s:S['names'].get(s) if S['names'] else {280720:'Secret Technique',282449:'Secret Technique',319190:'Black Powder',319175:'Black Powder',196819:'Eviscerate',441224:'Eviscerate'}.get(s)
    for g,m in S['members'].items():
        if str(m[1]) not in('261','Rogue-Subtlety'): continue
        b=bursts([r[0] for r in S['dealt'] if r[1]==g and nm(r[4])=='Secret Technique' and lo-30<=r[0]<=hi]);N[lab].append(len([x for x in b if x>=lo])/(hi-lo)*60);G[lab]+=[y-x for x,y in zip(b,b[1:])]
        f=bursts([r[0] for r in S['dealt'] if r[1]==g and nm(r[4]) in('Black Powder','Eviscerate') and lo<=r[0]<=hi],.6);FN[lab].append(len(f)/(hi-lo)*60)
        if lab=='ours':
            a=[x[0] for x in S['aura'] if x[1]==g and x[2]==185422 and x[3]==0];DG['aura Shadow Dance']+=[y-x for x,y in zip(a,a[1:])];N['dance']+= [len([x for x in a if lo<=x<=hi])/(hi-lo)*60]
            for x in S['ev']:
                if x[1]==g and x[3]=='cast' and lo<=x[0]<=hi and '280719' in str(x[4].get('spell')) and x[4].get('what')=='not_cast': W[(x[4].get('gate'),x[4].get('why'),x[4].get('line'))]+=1
                if x[1]==g and x[3]=='cast' and lo<=x[0]<=hi and '185313' in str(x[4].get('spell')) and x[4].get('what')=='not_cast': W[('dance',x[4].get('gate'),x[4].get('why'),x[4].get('line'))]+=1
        else:
            a=sorted(t for t,c,s,_ in S['casts'] if c==g and S['names'].get(s)=='Shadow Dance');N['dance logs']+=[len([x for x in a if lo<=x<=hi])/(hi-lo)*60];DG['logs Shadow Dance']+=[y-x for x,y in zip(a,a[1:])]
for k,v in N.items(): print(k,'a minute %.2f'%st.mean(v))
for k,v in FN.items(): print(k,'finishers a minute %.1f'%st.mean(v))
for k,v in list(G.items())+list(DG.items()): v=sorted(v);print(k,'gaps',len(v),'median %.0f'%st.median(v) if v else '',[round(x) for x in v][::max(1,len(v)//25)])
print(W.most_common(12))
