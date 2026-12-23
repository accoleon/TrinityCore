import json
from bel import *
def show(l,rows,B,mxs):
    for b in B:
        o=[]
        for w in('Holy','Elem','Arms','Subt','Blood'):
            x=[r for r in rows if r[1]==w and -17<r[0]-b<1]
            o.append(f"{w[:4]} {len([r for r in x if r[2]==1234846]):2}x {sum(r[3] for r in x if r[2]==1234846):4.0f}% rain {sum(r[3] for r in x if r[2]==1235405):3.0f}% thr {len([r for r in x if r[2]==1234734])}x{sum(r[3] for r in x if r[2]==1234734):4.0f}%")
        t=sum(r[3] for r in rows if r[1]!='Blood' and r[2]==1234846 and -17<r[0]-b<1); tt=sum(r[3] for r in rows if r[1]!='Blood' and r[2]in(1234846,1235405,1234734) and -17<r[0]-b<1)
        print(f"{l:9} +{b:3.0f} spores4 {t:4.0f}% all4 {tt:4.0f}% |",' | '.join(o))
R=json.load(open('ref.json')); a=237.3; S={'Holy':'Holy','Elemental':'Elem','Arms':'Arms','Subtlety':'Subt','Blood':'Blood'}
M={'Holy':.96e6,'Elem':1.04e6,'Arms':1.0e6,'Subt':.91e6,'Blood':1.9e6}
rows=[(r[0]-a,S[r[1]],r[3],100*(r[4]+r[5])/M[S[r[1]]]) for r in R['taken'] if -20<r[0]-a<260]
B=[];
for r in rows:
    if r[2] in BEL and r[0]>0 and (not B or r[0]-B[-1]>20): B.append(r[0])
show('log',rows,B,0)
for p in P:
    rows=[(t,role(n),d['spell'],100*(d['health_removed']+d['absorbed']+d['overkill'])/M.get(role(n),1e6)) for t,n,fe,ty,d in p['ev'] if (fe,ty)==('damage','taken') and d.get('spell') in(1234846,1235405,1234734)]
    show(p['id'],rows,[b[0][0] for b in bellows(p)],0)
