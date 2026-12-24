"""cmp.py A-keys.txt B-keys.txt : per key values, means, two-sided exact permutation chance"""
import ast,sys,itertools,statistics as st
def rd(f):
    out={}
    for l in open(f):
        if l.startswith("{'key'"): d=ast.literal_eval(l); out[d['key']]=d
    return out
A,B=rd(sys.argv[1]),rd(sys.argv[2])
F={"life of the first Avatar killed s":lambda d:next((x[1] for x in d['av'] if x[2]=="dead"),None),"first Avatar joins s":lambda d:d['av'][0][0] if d['av'] else None,"first Avatar's end s":lambda d:next((x[0]+x[1] for x in d["av"] if x[2]=="dead"),None),
"casts on Avatar %":lambda d:d['share'].get('Avatar',0) if d['n'] else None,"casts on Tomb %":lambda d:d['share'].get('Tomb',0) if d['n'] else None,"casts on Terra %":lambda d:d['share'].get('Terra',0) if d['n'] else None,"casts on Mauler %":lambda d:d['share'].get('Mauler',0) if d['n'] else None,
"tombs":lambda d:d['tombs'],"tomb median s":lambda d:d['tm'],"tomb p90 s":lambda d:d['t90'],"tombs > 7.5 s":lambda d:d['over75'],"Pulverize hits":lambda d:d['pulv'],"party damage M/10 s, 200-420 s":lambda d:d['dmg10'],"deaths":lambda d:d['deaths'],"wipes":lambda d:d['wipes'],"forces 300 s":lambda d:d['f300'],"forces 420 s":lambda d:d['f420']}
for n,f in F.items():
    a=[f(A[k]) for k in sorted(A)]; b=[f(B[k]) for k in sorted(B)]
    x=[v for v in a if v is not None]; y=[v for v in b if v is not None]
    z=x+y; d=abs(st.mean(x)-st.mean(y)); S=sum(z); nx,ny=len(x),len(y); hit=tot=0
    for c in itertools.combinations(z,nx):
        s=sum(c); tot+=1; hit+=abs(s/nx-(S-s)/ny)>=d-1e-9
    print(f"{n:32s} A {a}  mean {st.mean(x):.1f} | B {b}  mean {st.mean(y):.1f} | chance {hit/tot:.3f}")
