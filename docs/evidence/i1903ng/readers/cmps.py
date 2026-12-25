from split import *
A=sys.argv
def report(spec,run,n_boss=150,n_stack=60,ourspk="/tmp/ng/ours.pk",tag=None):
    ref=refside(run); O=pickle.load(open(ourspk,"rb"))
    rm=next(a for a,s in ref['members'].items() if s==spec)
    keys=[]
    for o in O:
        if set(o['members'].values())==set(ref['members'].values()): keys.append(o)
    for mode in ('stack',):
        n=n_boss if mode=='boss' else n_stack
        f=(lambda s:boss0(s['hits'])) if mode=='boss' else (lambda s:stack0(s['hits']))
        r0=f(ref); 
        z=[(o,f(o)) for o in keys if o['label']<'aj' or 'nd' in ourspk or ourspk.endswith('ours.pk')]; z=[(o,a) for o,a in z if a is not None]
        if mode=='boss': z=[(o,a) for o,a in z if bossend(o['hits'])-a>=n-5]
        RT,RC=table(ref,rm,r0,n,mode=='boss',ref['names'])
        tot=sum(x[0] for x in RT.values())
        T=defaultdict(lambda:[0]*5); C=Counter(); k=len(z)
        for o,a in z:
            m=next(g for g,s in o['members'].items() if s==spec)
            t,c=table(o,m,a,n,mode=='boss',ref['names'])
            for x,v in t.items():
                for i in range(5): T[x][i]+=v[i]
            C.update(c)
        ot=sum(x[0] for x in T.values())/max(k,1)
        print(f"\n== {spec} {run} {mode} {n}s ref0={r0:.0f} ours={[(o['label'],round(a)) for o,a in z]} DPS ref {tot/n/1e3:.0f}k ours {ot/n/1e3:.0f}k ratio {ot/tot:.2f}")
        print(f"{'spell':28}{'casts':>6}{'ours':>6} |{'hits':>6}{'ours':>7} |{'nc hit':>7}{'ours':>7} |{'crit':>5}{'ours':>5} |{'k/s':>6}{'ours':>6}{'gap%':>6}")
        for x in sorted(set(RT)|set(T)|{c for c in RC if RC[c]>1}|{c for c in C if C[c]>1},key=lambda x:-(RT[x][0] if x in RT else 0)+(T[x][0]/k if x in T else 0)):
            r=RT[x] if x in RT else [0]*5; o=T[x] if x in T else [0]*5
            fz=lambda a,b:a/b if b else 0
            print(f"{x[:27]:28}{RC[x]:6}{C[x]/max(k,1):6.1f} |{r[1]:6}{o[1]/k:7.1f} |{fz(r[3],r[4])/1e3:7.1f}{fz(o[3],o[4])/1e3:7.1f} |{100*fz(r[2],r[1]):5.0f}{100*fz(o[2],o[1]):5.0f} |{r[0]/n/1e3:6.1f}{o[0]/k/n/1e3:6.1f}{100*(r[0]-o[0]/k)/tot:6.1f}")
if __name__=="__main__":
    report(A[1],A[2],*(map(int,A[3:5])),*(A[5:6]))
