from track import *
# The way of each key: height and place at chosen seconds, and the farthest point before the stand.
for n,(inst,st,m) in enumerate(K,1):
    o=key(n,inst,st,m,12,60,False)
    r=d.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' order by t",(rn,inst)).fetchone()
    s=(r[0]-st)/1e3
    zs=[(o[k][0][3],k) for k in o if 20<=k<=s]
    stops=[k for k in o if 12<=k<s and o[k][1]<3.0]
    at8=next((k for k in o if o[k][2]>=10),None)
    print(n,'stood %.1f in8>=10 at %s'%(s,at8),'top z %.0f at %d'%max(zs),'walk12-40 %.0f'%sum(o[k][1] for k in o if 12<=k<=40),'south %.0f'%min(o[k][0][2] for k in o if k<=s),'slow secs',stops,{a:(b[1:3] and '(%.0f,%.0f)'%b[1:3]) for a in(24,28,32,36,40) if a in o for b in[o[a][0]]},'hp',' '.join('%d'%o[k][0][4] for k in(20,25,30,35,40,45) if k in o))
