"""table.py WORKDIR : per boss and spec, ours by group of pulls against the +24 logs: idle seconds per 100 s, of it walking (over 3 yd in the stretch) and
standing, yards walked per 100 s; damage taken by ability per minute in percent of the member's maximum health."""
import bisect,collections as C,math,pickle,sys
from pathlib import Path
import statistics as S
R,O=pickle.load(open(Path(sys.argv[1])/'bosses.pkl','rb'))
def idle(casts,w):
    out=[]
    for lo,hi in w:
        cur=lo
        for a,b,_ in casts:
            if b<=lo: continue
            if a>=hi: break
            if a-cur>0.05: out.append((cur,a))
            cur=max(cur,b)
        if hi-cur>0.05: out.append((cur,hi))
    return out
def yards(x,a,b):
    P=x['pos'];T=x.setdefault('_T',[q[0] for q in P]);i=max(0,bisect.bisect_left(T,a)-1);j=min(len(P)-1,bisect.bisect_right(T,b));d=0
    for q,r in zip(P[i:j],P[i+1:j+1]): d+=math.dist(q[1:3],r[1:3])
    return d
def group(x):
    if x['side']=='log': return 'log' if x['run']!='26968381' else 'ref'
    b=x['guid'] and x['enc']
    return f"ours+{x['level'] or '?'}{'B' if x.get('_blood') else 'b'}"
if __name__=='__main__':
    E=C.defaultdict(set)
    for x in O: E[x['run'],x['enc']].add(x['spec'])
    for x in O: x['_blood']='Blood' in E[x['run'],x['enc']]
    A=C.defaultdict(list)
    for x in R+O: A[x['boss'],x['spec'],group(x)].append(x)
    for k in sorted(A):
        v=A[k]; al=sum(b-a for x in v for a,b in x['alive'])
        if al<20: continue
        i=w=0
        for x in v:
            for a,b in idle(x['casts'],x['alive']):
                i+=b-a
                if yards(x,a,b)>3: w+=b-a
        yd=sum(yards(x,a,b) for x in v for a,b in x['alive'])
        t=C.Counter();n=C.Counter()
        for x in v:
            for e in x['taken']:
                if x['alive'][0][0]<=e[0]<=x['alive'][-1][1]+.1:
                    key=(e[2] or 'melee'); t[key]+=100*e[3]/(e[5] or x['mhp'] or 1); n[key]+=1
        print(f"{k[0][:12]:12} {k[1]:11} {k[2]:9} pulls {len(v):2} {al/len(v):4.0f}s idle {100*i/al:5.1f} walk {100*w/al:5.1f} stand {100*(i-w)/al:5.1f} yd {100*yd/al:4.0f} dps {sum(x['dmg'] for x in v)/al/1e3:5.0f}k taken%/min {sum(t.values())*60/al:4.0f}: "+' '.join(f"{a}:{q*60/al:.0f}({n[a]*60/al:.1f})" for a,q in t.most_common(8)))
