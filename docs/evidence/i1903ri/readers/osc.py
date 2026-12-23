"""seconds a key the melee dealers spend with their target over 15 yd away, a 2 s cycle of ground_walk and take_spot_behind, and moving under 2 yd/s net"""
import sys,sqlite3,json,collections as C; sys.path.insert(0,'qg'); import lib,bisect,math
S=lib.load('qz.pkl'); J='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
for t in('qr','qz'):
    db=sqlite3.connect(f'file:{J}{t}.sqlite?mode=ro',uri=True)
    for k,x in S.items():
        if k[:2]!=t: continue
        o=[]
        for sp in('Subtlety','Arms','Blood'):
            g=next(g for g,v in x.s['members'].items() if v[0]==sp); s0=x.s['start']
            r=[(tt,json.loads(p).get('what'),X,Y,json.loads(p).get('way_yd')) for tt,X,Y,p in db.execute("select t,x,y,payload from event where run_id=2 and guid=? and feature='spacing' and type='posture' and (payload like '%take_spot_behind%' or payload like '%ground_walk%') order by t",(g,))]
            n=0;sec=0; w=[q for q in r if q[1]=='ground_walk']
            for a,b in zip(w,w[1:]):
                if b[0]-a[0]<5000 and any(q[1]=='take_spot_behind' and a[0]<q[0]<b[0] for q in r[max(0,r.index(a)):r.index(b)+1]) and math.dist(a[2:4],b[2:4])<8 and (b[4] or 0)>15: n+=1; sec+=(b[0]-a[0])/1000
            o.append(f"{sp} {n}x {sec:.0f}s (ground_walk {len(w)}, behind {len(r)-len(w)})")
        print(k,' | '.join(o))
