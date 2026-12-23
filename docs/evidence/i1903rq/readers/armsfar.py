# what Arms does in the seconds of a 8+ wave it stands over 12 yd from a standing tank: the owner of its walk, and its distance off the stand
import sys,bisect,math,collections as C; sys.path.insert(0,'.'); import lib,ev
S=lib.load('rg.pkl'); ev.S={k:v.s for k,v in S.items()}
def at(p,t):
    j=min(len(p)-1,bisect.bisect_left(p,(t,))); return p[j][1:3]
for g in ('rga','rgb'):
    c=C.Counter(); n=0; o=C.Counter()
    for k in S:
        if k[:3]!=g: continue
        x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood']); far=set()
        for t in x.trash:
            if len(x.alive[t])>=8:
                n+=1; w=math.dist(at(pb,t-1.5),at(pb,t+1.5))>12; d=math.dist(at(pa,t),at(pb,t)); c[('walk ' if w else 'stand ')+('0-9' if d<9 else '9-12' if d<12 else '12-25' if d<25 else '25+')]+=1
                if not w and 12<=d<40: far.add(t)
        seen=set()
        for t,s,nm,by,X,Y,z,p in ev.rows(k,"(feature='steer' and type='leg') or (feature='owner' and type='claim') or feature='posture' or feature='assist'"):
            q=(int(t),nm+':'+str(p.get('caller') or p.get('what'))+(':'+str(p.get('reason'))[:28] if 'assist' in nm else ''))
            if s=='Arms' and int(t) in far and q not in seen: seen.add(q); o[q[1]]+=1
    print(g,'seconds',n,dict(c)); print('   ',o.most_common(12))
