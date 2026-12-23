"""choose.py: the server's choice replayed for every recorded decision: the packs of the gather in route order with their places, what was fought beside, the patrols the decision counted with their chances, the
party's model as it stood. `base` follows the base's rule (route order until one fails, 11 creatures beside a fight, two party-wide spikes never), `new` the changed one with the changed rows and rates."""
import collections as C, json, math, re, sys, sqlite3, replay as R
D=R.D; base,tree=R.libs(); R.rows(True); OLDR=dict(R.SEED); NEWR=dict(OLDR); NEWR[241816]=(OLDR[241816][0],55000); NEWR[245752]=(OLDR[245752][0],55000)
KY=str(R.TREE/'docs/evidence/i1903ky'); SP={}
for l in open(KY+'/spawns.tsv'):
    a=l.rstrip('\n').split('\t')
    if a[0].isdigit(): SP[int(a[0])]=(int(a[1]),float(a[3]),float(a[4]))
G='/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'; PULL={}; CH={}
for l in open(G):
    if m:=re.match(r'route (keystone(?:/blood)?) (\d+) spawn ([\d,]+)( into)?',l): PULL[m[1],int(m[2])]=[int(x) for x in m[3].split(',')]
SPIKE={245855,245146}   # their casts strike every member
def packs(rt,n):
    S=[s for s in PULL[rt,n] if s in SP]; out=[]
    while S:
        g=[S.pop(0)]; grew=True
        while grew:
            grew=False
            for s in list(S):
                if any(math.dist(SP[s][1:],SP[x][1:])<=10 for x in g): g.append(s); S.remove(s); grew=True
        out.append(g)
    return out
def units(f):
    """[(key, spawns)] of the decision in route order: the taken and the refused"""
    d=f['d']; rt='keystone/blood' if f['spec']=='Blood' else 'keystone'; ks=[x for x in d['route_pulls'].split(',')]; T=set(ks); ent={}
    for w in d['refused'].split():
        a,e,r=w.split(':'); ks.append(a); ent[a]=C.Counter(map(int,e.split(',')))
    ks=sorted(set(ks),key=lambda k:tuple(map(int,k.split('.')))); out=[]; byn=C.defaultdict(list)
    for k in ks: byn[int(k.split('.')[0])].append(k)
    for n,L in byn.items():
        if (rt,n) not in PULL: return None
        P=packs(rt,n)
        for k in L:
            if k in ent:
                j=next((i for i,p in enumerate(P) if C.Counter(SP[s][0] for s in p)==ent[k]),None)
                if j is None: j=next((i for i,p in enumerate(P) if not ent[k]-C.Counter(SP[s][0] for s in p)),None)
                if j is None: return None
                p=P[j]; left=C.Counter(ent[k]); q=[]
                for s in p:
                    if left[SP[s][0]]>0: left[SP[s][0]]-=1; q.append(s)
                P.pop(j); out.append((k,q))
            else: out.append((k,None))
        for i,(k,q) in enumerate(out):
            if q is None and k in L and P: out[i]=(k,P.pop(0) if len([1 for z in out if z[1] is None and z[0] in L])>1 else sum(P,[]))
    return sorted([(k,q) for k,q in out if q],key=lambda x:tuple(map(int,x[0].split('.')))),T
hp=lambda e,k:(R.HP.get((False,e)) or R.HP.get((True,e)) or 25e6)*k
def model(f,new):
    d=f['d']; mh=f['maxhp'].get('t',1.5e6); pools=[mh]+[v[2] or 1.0e6 for m,v in f['by'].items() if m[0]!='t']; rows=NEWR if new else OLDR
    reach=d['other_reach']; mj=f['src']=='mj'
    kit=dict(tr=d['tank_reach'],ht=d['tank_heal_taken'],hd=d['tank_heal_dealt'],ts=d['tank_spread'],os=d['other_spread'])
    if mj and f['spec']=='Blood': kit.update(tr=min(.22,d['tank_reach']),hd=.02,ts=1.15,os=1.22,ht=d['tank_heal_taken']*.28/.31)
    if new: reach={'Blood':.65,'Brewmaster':.73}[f['spec']]
    b=[1.0,mh,kit['tr'],1.0,kit['ht'],kit['hd'],d['tank_heal_health'],kit['ts'],0.0]
    for q in pools[1:]: b+=[0.0,q,reach/4,d['other_own'],0,0,0,kit['os'],0]
    return rows,b
RATES=(1.6,14.0),(.97,7.75); LIM=[(.40,.32),(.25,.20)]
def chance(f,U,bes,j,new,spikes=True):
    """U: [(key, spawns)] taken"""
    d=f['d']; k=R.mult(f['level'])/R.mult(24); rows,b=model(f,new); T=[]; at=0.0; prev=None; seen=[]
    for key,sp in U:
        c=SP[sp[0]][1:]
        if prev or bes: at+=max(0.0,(math.dist(prev,c) if prev else 40)-25)/8
        prev=c
        for s in sp:
            e=SP[s][0]
            if e in rows: T.append((hp(e,k),e,rows[e][0]*k,rows[e][1]*k,at,0.0)); seen.append((e,key,at))
    for l in bes: T.append((l[0],l[1],rows[l[1]][0]*k,rows[l[1]][1]*k,0.0,1.0)); seen.append((l[1],'fight',0.0))
    draw=max(d['proj_draw_s'] if False else 13.0,at+4); p=[draw,d['d1'],d['aoe_exp'],float(d['lust']),.5,d['burst_ready'],d['party_heal'],0.0,k]
    own={s for _,sp in U for s in sp}; J=[x for x in j if x[0] not in own]; grp=sorted({(x[3],x[2]) for x in J},key=lambda x:abs(x[1]-.5))[:3]; tot=0.0; kill=0; tk=0
    for m in range(1<<len(grp)):
        w=1.0; X=list(T); Z=list(seen)
        for i,g in enumerate(grp):
            w*=g[1] if m>>i&1 else 1-g[1]
            if m>>i&1:
                for s,e,ch,sec in J:
                    if (sec,ch)==g and e in rows: X.append((hp(e,k),e,rows[e][0]*k,rows[e][1]*k,float(sec),0.0)); Z.append((e,'p%d'%s,sec))
        if w<=0: continue
        meet=[(a,c) for i,a in enumerate(Z) for c in Z[i+1:] if a[0] in SPIKE and c[0] in SPIKE and (not new or a[1]!=c[1])]
        X.sort(key=lambda x:x[4]); o=(D*5)(); t=[y for x in X for y in x]; a=lambda v:(D*len(v))(*v)
        L=base; L.project.restype=D; L.constants(D(RATES[new][0]),D(RATES[new][1])); L.project(len(X),a(t),len(b)//9,a(b),a(p),o); q=1-math.exp(-min(50,o[0]+o[1]))
        if o[2]<0 or (spikes and meet): q=1.0
        tot+=w*q
        if m==(1<<len(grp))-1 or not grp: kill=o[2]
        tk=o[0]
    return tot,kill,len(T)-len(bes)
def linked(a,b): return any(math.dist(SP[x][1:],SP[y][1:])<=10 for x in a[1] for y in b[1])
def close(S,U):
    S=list(S); g=True
    while g:
        g=False
        for u in U:
            if u not in S and any(linked(x,u) for x in S): S.append(u); g=True
    return [u for u in U if u in S]
def passes_by(S,out):
    """whether the straight legs between the taken packs lead through the reach of one left out"""
    for a,b in zip(S,S[1:]):
        ax,ay=SP[a[1][0]][1:]; bx,by=SP[b[1][0]][1:]; L=max(1e-6,(bx-ax)**2+(by-ay)**2)
        for o in out:
            for s in o[1]:
                x,y=SP[s][1:]; t=max(0,min(1,((x-ax)*(bx-ax)+(y-ay)*(by-ay))/L))
                if math.dist((x,y),(ax+t*(bx-ax),ay+t*(by-ay)))<=20: return True
    return False
def setup(f):
    d=f['d']; u=units(f)
    if not u: return None
    U,T=u; b=sorted((l for l in f['life'].values() if l[2] in OLDR and l[0]<0),key=lambda l:-l[1])[:d['beside']]; k=R.mult(f['level'])/R.mult(24)
    bes=[(min(l[3],hp(l[2],k)) if l[4] else hp(l[2],k),l[2]) for l in b]; j=[]
    for x in filter(None,d['patrols'].split(',')): s,e,sec,ch=x.split(':'); j.append((int(s),int(e),int(ch)/100,int(sec)))
    return U,T,bes,j
def choose(f,new,subset=True,bound=True):
    U,T,bes,j=setup(f); lim=LIM[new][1 if bes else 0]*f['d'].get('scale',1); head=next((u for u in U if u[0] in T),U[0]); best=close([head],U); c=chance(f,best,bes,j,new); fail=None; forced=c[0]>lim
    last=best
    for i in range(1,len(U)+1):
        S=close([head]+U[:i],U)
        if len(S)<=len(last): continue
        last=S; n=sum(len(u[1]) for u in S)
        if bes and ((not new and n+len(bes)>11) or (new and n+len(bes)>MAXN)): fail='size'; break
        q=chance(f,S,bes,j,new)
        if q[0]>lim: fail='chance'; break
        best,c,forced=S,q,False
    if new and subset and fail and not forced:
        n=lambda S:sum(hp(SP[s][0],1) for u in S for s in u[1]); asked=0; cand=[(n(best),best,c)]
        for u in last:
            if u==head or asked>=8: continue
            S=[x for x in last if x!=u]
            if len(close(S,U))!=len(S) or n(S)<=n(best) or passes_by(S,[x for x in U if x not in S]) or (bes and sum(len(x[1]) for x in S)+len(bes)>MAXN): continue
            asked+=1; q=chance(f,S,bes,j,new)
            if q[0]<=lim: cand.append((n(S),S,q))
        S,q=max(cand,key=lambda x:(x[0],-x[2][0]))[1:]
        for u in U:
            if u in S or u in last or asked>=8: continue
            Z=close(S+[u],U)
            if any(x in last and x not in S for x in Z) or passes_by(Z,[x for x in U if x not in Z]) or (bes and sum(len(x[1]) for x in Z)+len(bes)>MAXN): continue
            asked+=1; r=chance(f,Z,bes,j,new)
            if r[0]<=lim: S,q=Z,r
        best,c=S,q
    return best,c,fail,forced
MAXN=22
if __name__=='__main__':
    if '--lim' in sys.argv: LIM[1]=tuple(map(float,sys.argv[sys.argv.index('--lim')+1].split(',')))
    tot=C.defaultdict(lambda:[0,0,0,0,0,0,0]); off=[]
    for f in R.F:
        if f['src'] not in('nb','mj') or f['o'].get('free') or f['boss']: continue
        s=setup(f)
        if not s: print('not rebuilt',f['src'],f['group'][-2:],f['d']['route_pulls']); continue
        U,T,bes,j=s; took=[u for u in U if u[0] in T]; r=chance(f,took,bes,j,False)
        if f['src']=='nb': off.append(abs(r[0]-f['d']['proj_death_chance']))
        b=choose(f,False); n=choose(f,True); c=lambda S:sum(len(u[1]) for u in S); x=tot[f['src'],f['level']]; x[0]+=1; x[1]+=c(took); x[2]+=c(b[0]); x[3]+=c(n[0]); x[4]+=c(U)
        if '--rows' in sys.argv and f['src'] in sys.argv: print(f['src'],f['group'][-2:],f['level'],round(f['at']),'took',c(took),'+',len(bes),'of',c(U),'stored %.2f replayed %.2f'%(f['d']['proj_death_chance'],r[0]),'| base',c(b[0]),'%.2f'%b[1][0],b[2],'| new',c(n[0]),'%.2f'%n[1][0],n[2],','.join(u[0] for u in n[0]) if c(n[0])!=c(took) else '','forced' if n[3] else '')
    off.sort(); print('replayed chance off the stored one: median %.3f, nine of ten within %.3f of %d'%(off[len(off)//2],off[int(.9*len(off))],len(off)))
    for k,x in sorted(tot.items()): print(*k,'decisions',x[0],'took',x[1],'base replay',x[2],'new',x[3],'of',x[4])
