# The members farther than 30 yd at the stand, second by second: distance to the tank, own speed, and what the member did.
from track import *
from collections import Counter
for n,(inst,st,m) in enumerate(K,1):
    s=(d.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' order by t",(rn,inst)).fetchone()[0]-st)/1e3
    P={a:{} for a in m}
    for a,g in m.items():
        for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,st+11000,st+62000)): P[a][int((t-st)/1000)]=(x/100,y/100)
    row={}
    for a in m:
        if a=='Brew': continue
        v={k:round(math.dist(P[a][k],P['Brew'][k])) for k in P[a] if k in P['Brew']}
        still=sum(1 for k in range(18,int(s)) if k in P[a] and k-1 in P[a] and math.dist(P[a][k],P[a][k-1])<2.5)
        walk=sum(math.dist(P[a][k],P[a][k-1]) for k in range(18,int(s)+1) if k in P[a] and k-1 in P[a])
        row[a]=(v,still,round(walk))
    print(n,'%.1f'%s,'| '.join(f'{a} at 18/22/26/30/34 s '+'/'.join(str(v.get(k,'-')) for k in(18,22,26,30,34))+f', still {q} s, walked {w} yd' for a,(v,q,w) in row.items()))
