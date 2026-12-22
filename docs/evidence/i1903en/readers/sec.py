"""Per-second table of ours (p_<set>.pkl) and of the references: healer distance to every living member, health, busy share. -> sec_ours.pkl, sec_ref.pkl"""
import pickle,json,bisect,math,sys,collections
OFFGCD={378081,108271,57994,79206,33697,20572,26297,16191,1297761,192077}
GCD=1280
def interp(L,t,gap=4000):
    i=bisect.bisect_left(L,(t,)); 
    if i==0: return L[0][1:4] if L and L[0][0]-t<gap/2 else None
    if i==len(L): return L[-1][1:4] if t-L[-1][0]<gap/2 else None
    a,b=L[i-1],L[i]
    d=math.hypot(a[1]-b[1],a[2]-b[2])
    if b[0]-a[0]>gap and d>3: return None
    if d>60 and b[0]-a[0]<3000: return a[1:4]
    k=(t-a[0])/max(1,b[0]-a[0]); return tuple(a[j]+(b[j]-a[j])*k for j in (1,2,3))
def last(L,t,gap):
    i=bisect.bisect_right(L,(t,float('inf')))-1
    return L[i] if i>=0 and t-L[i][0]<=gap else None
def union(I):
    out=[]
    for a,b in sorted(I):
        if out and a<=out[-1][1]: out[-1][1]=max(out[-1][1],b)
        else: out.append([a,b])
    return out
def cover(U,a,b):
    s=0; i=max(0,bisect.bisect_right(U,[a])-1)
    for x,y in U[i:]:
        if x>=b: break
        s+=max(0,min(b,y)-max(a,x))
    return s
def table(t0,t1,fight,pos,hp,busy,dead,extra=None):
    f=sorted(fight); U=union(busy); rows=[]
    for t in range(t0,t1,1000):
        i=bisect.bisect_left(f,t-1500); 
        if not(i<len(f) and f[i]<=t+1500): continue
        h=interp(pos['healer'],t+500); 
        r=dict(t=t,dead={m for m in pos if any(a<=t+500<b for a,b in dead.get(m,()))},h=h,d={},hp={},busy=cover(U,t,t+1000)/1000)
        for m in pos:
            if m=='healer': 
                q=last(hp[m],t+500,15000); r['hp'][m]=q[1]/q[2]*100 if q and q[2] and q[1] is not None else None; continue
            if m in r['dead'] or h is None: continue
            p=interp(pos[m],t+500)
            if p: r['d'][m]=math.dist(p,h) if ours else math.hypot(p[0]-h[0],p[1]-h[1])
            q=last(hp[m],t+500,15000); r['hp'][m]=q[1]/q[2]*100 if q and q[2] and q[1] is not None else None
        a=interp(pos['healer'],t); b=interp(pos['healer'],t+1000); r['v']=math.hypot(a[0]-b[0],a[1]-b[1]) if a and b else None
        a=interp(pos['tank'],t); b=interp(pos['tank'],t+1000); r['vt']=math.hypot(a[0]-b[0],a[1]-b[1]) if a and b else None
        rows.append(r)
    return rows
def our_casts(P):
    B=[]; C=[]
    H=[(t,ty,json.loads(pl)) for t,ro,f,ty,pl in P['ev'] if ro=='healer' and f=='rotation' and ty in('cast','cast_verified','cast_unverified')]
    st=None
    for t,ty,d in H:
        if ty=='cast' and d.get('what')=='face_hold':
            st=(t,d.get('cast_ms',0),d['spell'])
            if st[1]>0: B.append([t,t+st[1]]); C.append((t,d['spell'],'bar',st[1]))
        elif ty=='cast' and d.get('what')=='face_hold_end' and st:
            if B and B[-1][0]==st[0]: B[-1][1]=min(B[-1][1],t)
            st=None
        elif ty!='cast':
            w=d.get('why') or ''
            if 'read_ms' in d: s=t-d['read_ms']
            elif w.startswith('no observable'): s=t
            else: continue
            if any(abs(s-c[0])<150 and c[1]==d['spell'] for c in C[-8:]): 
                if d['spell'] not in OFFGCD: B.append([s,s+GCD])
                continue
            C.append((s,d['spell'],'inst',0))
            if d['spell'] not in OFFGCD: B.append([s,s+GCD])
    return B,sorted(C)
def deaths(P):
    D=collections.defaultdict(list)
    for r in P['taken']:
        if r[6]:
            t=r[0]; m=r[1]; e=None
            for q in P['hp'][m][bisect.bisect_right(P['hp'][m],(t+500,float('inf'),float('inf'))):]:
                if q[1] and q[0]>t+500: e=q[0]; break
            D[m].append((t,e or 1<<62))
    return D
if __name__=='__main__':
    ours=True; O=[]
    for s in ('dd','df','dg','dn'):
        for P in pickle.load(open(f'p_{s}.pkl','rb')):
            for k in P['hp']: P['hp'][k]=[(a,b or 0,c) for a,b,c in P['hp'][k]]
            B,C=our_casts(P)
            if not P['fight']: continue
            D=deaths(P)
            # the run ends at the first wipe (all five down at once)
            T=[x[0] for v in D.values() for x in v]; wipe=min((t for t in sorted(T) if sum(any(a<=t<b for a,b in D[m]) for m in P['mem'])==5),default=None)
            rows=table(P['t0'],max(P['fight']),P['fight'],P['pos'],P['hp'],B,D)
            O.append(dict(set=s,run=P['run'],suf=P['suf'],t0=P['t0'],rows=rows,casts=C,dead=dict(D),wipe=wipe))
        print(s,len(O),flush=True)
    pickle.dump(O,open('sec_ours.pkl','wb'))
