# Arms' seconds 12-25 yd from a standing tank in waves of 8+: who owns the walk, what Arms does; episodes
import sys,bisect,math,collections as C,lib,ev,json,pickle
S=lib.load('rg.pkl'); ev.S={k:v.s for k,v in S.items()}
def at(p,t):
    j=bisect.bisect_left(p,(t,)); a=p[max(0,j-1)]; b=p[min(len(p)-1,j)]
    if b[0]-a[0]<=0: return a[1:3]
    if t-a[0]>3 and b[0]-t>3: return None
    f=min(1,max(0,(t-a[0])/(b[0]-a[0]))); return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]))
if __name__=='__main__':
    out={}
    for g in ('rga','rgb'):
        tot=C.Counter(); own=C.Counter(); mv=C.Counter(); eps=[]; n=0
        for k in sorted(S):
            if k[:3]!=g: continue
            x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood'])
            R=[r for r in ev.rows(k,"feature in('owner','hazard','steer','posture','assist','walk') or type in('claim','release','walk')") if r[1]=='Arms']
            cl=[]; cur=None
            for t,s,nm,by,X,Y,z,p in R:
                if nm=='Movement.owner.claim': cur=[t,1e9,p.get('owner'),p.get('caller')]; cl.append(cur)
                elif nm=='Movement.owner.release' and cur and cur[1]>t: cur[1]=t
                elif nm=='Movement.owner.claim' : pass
            for a,b in zip(cl,cl[1:]): a[1]=min(a[1],b[0])
            prev=None
            for t in x.trash:
                if len(x.alive[t])<8: continue
                a,b,b0,b1=at(pa,t+.5),at(pb,t+.5),at(pb,t-1),at(pb,t+2)
                if not(a and b and b0 and b1): tot['?']+=1; continue
                w=math.dist(b0,b1)>12; d=math.dist(a,b); tot[('walk ' if w else 'stand ')+('0-9' if d<9 else '9-12' if d<12 else '12-25' if d<25 else '25+')]+=1
                if w or not 12<=d<25: continue
                n+=1; a0,a1=at(pa,t),at(pa,t+1); m='moves' if a0 and a1 and math.dist(a0,a1)>2 else 'stands'
                o=next((c for c in reversed(cl) if c[0]<=t+1 and c[1]>=t),None); o=f'{o[2]}:{o[3]}' if o else 'none'
                own[o]+=1; mv[(m,o.split(':')[0])]+=1
                if prev and t-prev[1]<=2 and prev[0]==k: prev[1]=t; prev[2].append(o); prev[3].append(round(d))
                else: prev=[k,t,[o],[round(d)],t]; eps.append(prev)
        print(g,dict(tot)); print('  far+standing tank',n,own.most_common(14)); print('  ',mv.most_common(12)); print('  episodes',len(eps),'length',C.Counter(min(12,e[1]-e[4]+1) for e in eps))
        out[g]=[(e[0],e[4],e[1],C.Counter(e[2]).most_common(2),e[3]) for e in eps]
        for e in sorted(out[g],key=lambda e:e[1]-e[2])[:14]: print('     ',e)
    pickle.dump(out,open('eps.pkl','wb'))
