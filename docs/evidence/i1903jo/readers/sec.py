"""sec.py REF.pkl NAME=PKL,PKL.. [-v]: -10 to +35 s in 5 s bins, per member: damage (M) on the first Spirit / the Effigies / the rest, seconds without a cast, seconds over 8 yd (centre) from the Spirit while the party fights it, damage a
cast, second of each cooldown; the reference beside the median of the parties."""
import sys; sys.path.insert(0,'rd')
from common import *
import bisect
CD={'tank':{132578:'Niuzao',115203:'Fort',1241309:'pot'},'Feral':{102543:'Incarn',5217:'Tiger',1243807:'Frenzy',274837:'Frenzy'},'Arms':{107574:'Avatar',167105:'Smash',446035:'Blade',227847:'Blade',260708:'Sweep'},'Outlaw':{13750:'AR',51690:'KS',13877:'BF',1214909:'RtB',271877:'BRush'}}
B=[(-10,-5),(-5,0),(0,5),(5,10),(10,15),(15,20),(20,25),(25,30),(30,35)]
def pos(P):
    D=C.defaultdict(list)
    for t,m,x,y in P.get('pos',[]): D[m].append((t,x,y))
    for v in D.values(): v.sort()
    return D
def near(v,t,g=1.5):
    i=bisect.bisect_right(v,(t,1e9,1e9))-1; b=None
    for j in (i,i+1):
        if 0<=j<len(v) and abs(v[j][0]-t)<g and (b is None or abs(v[j][0]-t)<abs(b[0]-t)): b=v[j]
    return b
def one(P):
    k=next((x[5] for x in sorted(P['done'],key=lambda x:x[0]) if x[4]==SPIRIT and x[0]>-15),None); r={}
    kill=next((x[0] for x in P['done'] if x[5]==k and x[6]),99); D=pos(P); S=[]
    for t,d,U in P.get('pack',[]):
        c=[(t,float(u[1]),float(u[2])) for u in U if u[0]==str(SPIRIT)]
        if c: S.append(c[0])
    dead=C.defaultdict(lambda:999)
    for t,m,_ in P.get('deaths',[]): dead[m]=min(dead[m],t) if t>-15 else dead[m]
    for m in ORDER:
        a=[[0,0,0] for _ in B]
        for x in P['done']:
            if x[1]!=m: continue
            for i,(lo,hi) in enumerate(B):
                if lo<=x[0]<hi: a[i][0 if x[5]==k else 1 if x[4]==EFFIGY else 2]+=x[3]/1e6
        ct=sorted({round(x[0],2) for x in P['casts'] if x[1]==m and -12<x[0]<36 and x[2] in OFF[m]})
        idle=[0]*len(B)
        for i,(lo,hi) in enumerate(B):
            n=sum(lo<=t<hi for t in ct); idle[i]=n
        far=[0]*len(B)
        for i,(lo,hi) in enumerate(B):
            for t in range(lo,hi):
                p,q=near(D[m],t+.5),near(S,t+.5)
                if p and q and t<kill and ((p[1]-q[1])**2+(p[2]-q[2])**2)**.5>8: far[i]+=1
        cds=C.defaultdict(list)
        for x in sorted(P['casts']):
            if x[1]==m and x[2] in CD.get(m,{}) and -40<x[0]<36: cds[CD[m][x[2]]].append(round(x[0],1))
        r[m]=(a,idle,far,dict(cds),dead[m])
    return r
# casts that cost a global cooldown and strike (one list for both sides, by member)
def offs(R,O):
    o={}
    for m in ORDER:
        c=C.Counter()
        for P in [R]+list(O.values()):
            dm={x[2] for x in P['done'] if x[1]==m}
            for x in P['casts']:
                if x[1]==m: c[x[2]]+=1
        o[m]=set(c)
    return o
if __name__=="__main__":
    R=pickle.load(open(sys.argv[1],'rb')); n,fs=sys.argv[2].split('='); O={}
    for f in fs.split(','): O.update(pickle.load(open(f,'rb')))
    SKIP={1241059,119582,115399,322101,33891,379,5394}|{115203}
    OFF={m:s-SKIP for m,s in offs(R,O).items()}
    r=one(R); A={s:one(P) for s,P in O.items()}
    f1=lambda v:' '.join(f'{x:5.1f}' for x in v); f0=lambda v:' '.join(f'{x:5.0f}' for x in v)
    print('bins from',' '.join(f'{a:5}' for a,_ in B))
    for m in ORDER:
        if m=='healer': continue
        print('==',m)
        for j,l in enumerate(('Spirit','Effigy','rest')):
            q=[[A[s][m][0][i][j] for s in A if A[s][m][4]>B[i][1]] for i in range(len(B))]
            print(f'  {l:7} ref {f1([x[j] for x in r[m][0]])} = {sum(x[j] for x in r[m][0][:8]):5.1f} | ours {f1([med(v) or 0 for v in q])} = {sum(med(v) or 0 for v in q[:8]):5.1f}')
        q=[[A[s][m][1][i] for s in A if A[s][m][4]>B[i][1]] for i in range(len(B))]
        print(f'  casts   ref {f1(r[m][1])} = {sum(r[m][1][:8]):5.1f} | ours {f1([med(v) or 0 for v in q])} = {sum(med(v) or 0 for v in q[:8]):5.1f}')
        q=[[A[s][m][2][i] for s in A if A[s][m][4]>B[i][1]] for i in range(len(B))]
        print(f'  s over 8 yd                                                                      | ours {f1([sum(v)/max(1,len(v)) for v in q])}')
        print('  cooldowns ref',r[m][3])
        for s in A: print('     ',s,A[s][m][3])

