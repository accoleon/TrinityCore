# per fight (cut at the tank's death, as BotGatherCapacity::Learn) and entry: worst one-creature hit H and the worst sum S at n creatures
import pickle,collections,statistics as st
W=5000
def fights(f,key=None):
    T,A=pickle.load(open(f,'rb'))
    alive=collections.defaultdict(list); start=collections.defaultdict(list)
    for (p,s),(a,b,e) in A.items(): alive[p].append((a,b,e,s))
    by=collections.defaultdict(list)
    for r in T: by[r[1][-2:]].append(r)
    out=[]
    for p,L in by.items():
        if key and p[0]!=key: continue
        L.sort(key=lambda r:r[0]); fs=[];cur=[]
        for x in L:
            if cur and x[0]-cur[-1][0]>8000: fs.append(cur);cur=[]
            cur.append(x)
            if x[10] and x[1].startswith('Viado'): fs.append(cur);cur=[]
        if cur: fs.append(cur)
        for k,f in enumerate(fs):
            t0,t1=f[0][0],f[-1][0]
            if t1-t0<4000: continue
            if any(not x[1].startswith('Viado') for x in f) and all(not x[1].startswith('Viado') for x in f): continue
            ent={}
            for a,b,e,s in alive[p]:
                o=min(b,t1)-max(a,t0)
                if o>0: d=ent.setdefault(e,dict(H=0,S={},sec=0,seen=[])); d['sec']+=o/1000; d['seen'].append((a,b))
            seq=collections.defaultdict(list)
            for x in f:
                if not x[1].startswith('Viado') and x[5]+x[6]>0: seq[(x[1],x[3])].append((x[0],x[2],x[5]+x[6]))
            for (m,e),q in seq.items():
                d=ent.setdefault(e,dict(H=0,S={},sec=5,seen=[(t0,t1)])); i=0
                for j in range(len(q)):
                    while q[j][0]-q[i][0]>=W: i+=1
                    per=collections.Counter()
                    for x in q[i:j+1]: per[x[1]]+=x[2]
                    n=max(1,sum(1 for a,b in d['seen'] if a-500<=q[j][0] and b>=q[i][0]-500))
                    d['H']=max(d['H'],max(per.values())); d['S'][n]=max(d['S'].get(n,0),sum(per.values()))
            # an n that stood with no hit on a member counts as 0
            for e,d in ent.items():
                ev=sorted([(max(a,t0),1) for a,b in d['seen']]+[(min(b,t1),-1) for a,b in d['seen']]); n=0;last=None;dur=collections.Counter()
                for t,s in ev:
                    if last is not None: dur[n]+=t-last
                    n+=s;last=t
                for n,ms in dur.items():
                    if n>0 and ms>=W: d['S'].setdefault(n,0)
                d['dur']=dur
            out.append((p,t0,{e:d for e,d in ent.items() if d['sec']>=3}))
    return out
def table(F):
    E=collections.defaultdict(list)
    for p,t,ent in F:
        for e,d in ent.items(): E[e].append(d)
    return E
def fitc(D,H,lo=2):
    a=b=0
    for d in D:
        for n,s in d['S'].items():
            if n>=lo and d['dur'].get(n,0)>=W: a+=(s/H-1)*(n-1); b+=(n-1)**2
    return (a/b if b else None),b
if __name__=='__main__':
    tr=fights('dd5.pkl')+fights('cz7.pkl'); Etr=table(tr)
    te={'pr1 +24':table(fights('pr1.pkl','u')),'pr1 +20':table(fights('pr1.pkl','t'))}
    A=B=0; seeds={}
    for e,D in sorted(Etr.items()):
        if len(D)<8: continue
        H=st.mean(d['H'] for d in D); Sm=st.mean(max(d['S'].values(),default=0) for d in D)
        q=sorted(d['H'] for d in D); hit=[x for x in q if x>0]
        if H<=0: continue
        c,w=fitc(D,H); seeds[e]=(H,c,Sm)
        if c is not None and H>1e5: A+=c*w;B+=w
        bn=collections.defaultdict(list)
        for d in D:
            for n,s in d['S'].items():
                if d['dur'].get(n,0)>=W: bn[n].append(s/H)
        print(e,'fights',len(D),'with hit',len(hit),'H %.0fk'%(H/1e3),'med %.0f p90 %.0f max %.0f'%(q[len(q)//2]/1e3,q[int(.9*(len(q)-1))]/1e3,q[-1]/1e3),'S %.0fk'%(Sm/1e3),'>2H %.2f <H/2 %.2f'%(sum(x>2*H for x in q)/len(q),sum(x<H/2 for x in q)/len(q)),'c',c and round(c,2),'|',' '.join(f'{n}:{st.mean(v):.2f}/{len(v)}' for n,v in sorted(bn.items())))
    C=A/B; print('pooled c',round(C,3))
    for nm,E in te.items():
        err=collections.defaultdict(lambda:[0,0,0])
        print('==',nm)
        for e,D in sorted(E.items()):
            if e not in seeds: continue
            H0,c,Sm=seeds[e]; H=st.mean(d['H'] for d in D)
            sc=H/H0 if H else 1
            bn=collections.defaultdict(list)
            for d in D:
                for n,s in d['S'].items():
                    if d['dur'].get(n,0)>=W: bn[n].append(s)
            print(e,'H %.0fk (train %.0fk)'%(H/1e3,H0/1e3),'fights',len(D),' '.join(f'{n}:{st.mean(v)/1e3:.0f}/{len(v)}' for n,v in sorted(bn.items())))
            for n,v in bn.items():
                for s in v:
                    for rule,p in (('sum row',Sm*sc),('one hit',H),('pooled c',H*(1+C*(n-1))),('entry c',H*(1+max(0,c or 0)*(n-1)))):
                        q=err[(rule,'n1-3' if n<4 else 'n4+')]; q[0]+=p-s;q[1]+=abs(p-s);q[2]+=1
        for k,v in sorted(err.items()): print('  ',k,'bias %.0fk abs %.0fk n %d'%(v[0]/v[2]/1e3,v[1]/v[2]/1e3,v[2]))
