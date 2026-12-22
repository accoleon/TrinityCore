"""The learned store before and after the one rule, on the logged hits of the archives (extract.py's h_<set>.pkl).
Every hit is what a store of its run learns, in order; the estimate of a hit is the store's average before it. Before = the average of
landed hits; after = the average of landed / share, times the share that stands as the hit is taken. The window judged at a member is
the 2.5 s from 0.3 s before each hit, with the hits that really came (the reader knows which hit comes, not how large it is). Fortifying Brew 115203 is left out: in the archives it applied no aura that lowers damage."""
import pickle,collections,statistics as st,bisect,sys
DIR='/tmp/i1903fm'
CLS={10:'tank',7:'healer',1:'arms',4:'outlaw',11:'feral'}
# cast -> (ms, share of every hit, share of an area hit, share of a non physical hit)
AURA={108271:(12000,.6,1,1),22812:(8000,.7,1,1),61336:(6000,.4,1,1),118038:(8000,.7,1,1),1966:(6000,.8,.6,1),5277:(10000,.8,1,1),23920:(5000,1,1,.8),386208:(10**9,.85,1,1)}
med=lambda L: st.median(L) if L else float('nan')
def load(s):
    d=pickle.load(open(f'{DIR}/h_{s}.pkl','rb')); b=d['bots']; per=collections.defaultdict(list)
    for r,g,t,sp in d['C']:
        if sp in AURA: per[(r,g)].append([t,t+AURA[sp][0],sp])
        if sp==386164:
            for x in per[(r,g)]:
                if x[2]==386208 and x[1]>t: x[1]=t
    for r,g,t,q in d['D']:
        pass
    return d,b,per
def area_spells(sets):
    """spells an Outlaw takes at 0.62 or less of their size under Feint: area avoidance applies"""
    A=collections.defaultdict(lambda:([],[]))
    for s in sets:
        d,b,per=load(s)
        for h in d['H']:
            r,t,g=h[:3]
            if CLS.get(b[g][1])!='outlaw' or h[5]==0: continue
            A[h[5]][any(x[2]==1966 and x[0]<=t<x[1] for x in per[(r,g)])].append(h[8])
    return {k:round(med(v[1])/med(v[0]),2) for k,v in A.items() if len(v[0])>=8 and len(v[1])>=8}
def share(per,r,g,at,now,spell,school,area):
    """what the auras standing on the member at \\a at leave of the hit; \\a now: only those cast by then are known"""
    m=1.
    for a,e,sp in per.get((r,g),()):
        if a<=now and at<e and a<=at: _,al,ar,mg=AURA[sp]; m*=al*(ar if area else 1)*(mg if school!=1 else 1)
    return m
def walk(s,AREA):
    d,b,per=load(s); O={};N={};cnt=collections.Counter(); out=[]
    for h in d['H']:
        r,t,g,ent,src,sp,sch,kind,amt,hp,mx,killed,ta,ab,orig,rem=h; ro=CLS.get(b[g][1]); k=(r,ent,sp,kind,ro=='tank' and sp==0)
        sh=share(per,r,g,t,t,sp,sch,sp in AREA); eo=O.get(k); en=N.get(k)
        out.append(dict(r=r,t=t,g=g,ro=ro,sp=sp,src=src,k=k,amt=amt,hp=hp+rem if hp is not None else None,mx=mx,killed=killed,ab=ab,sh=sh,eo=eo if cnt[k]>=3 else None,en=en if cnt[k]>=3 else None,sch=sch))
        cnt[k]+=1; w=min(cnt[k],20)
        O[k]=amt if eo is None else eo+(amt-eo)/w; N[k]=amt/sh if en is None else en+(amt/sh-en)/w
    return d,b,per,out,O,N
if __name__=='__main__':
    ALL=sys.argv[1:] or ['dd','df','dg','dn','dj']; groups=(('  '.join(ALL),ALL),) if sys.argv[1:] else (('dd df dg dn',ALL[:4]),('dj (held out)',ALL[4:]))
    ar=area_spells(ALL); AREA={k for k,v in ar.items() if v<=.62}
    print('spells Feint lowers as area damage (median under it / without):',{k:ar[k] for k in sorted(AREA)}); print('others:',{k:v for k,v in ar.items() if k not in AREA})
    for nm,sets in groups:
        E=collections.defaultdict(list); B=[]; J=collections.defaultdict(collections.Counter); S=collections.defaultdict(collections.Counter); dead=collections.Counter()
        for s in sets:
            d,b,per,out,O,N=walk(s,AREA); B+=[O[k]/N[k] for k in O]
            by=collections.defaultdict(list)
            for x in out:
                by[(x['r'],x['g'])].append(x); dead[x['ro']]+=x['killed']
                if x['eo'] and x['ro']: E[(x['ro'],'stands' if x['sh']<1 else 'none')].append((x['eo']/x['amt'],x['en']*x['sh']/x['amt']))
            dec=collections.defaultdict(list)
            for r,g,t,q in d['D']: dec[(r,g)].append((t,q['spell']))
            for r,g,t,q in d['I']:
                if q['category']=='heal_potion': dec[(r,g)].append((t,'potion'))
            for (r,g),L in by.items():
                T=[x['t'] for x in L]; ro=L[0]['ro']
                if not ro: continue
                def win(now,ahead=2500):
                    i=bisect.bisect_left(T,now); a=c=v=0.; n=0; passing=False
                    while i<len(L) and L[i]['t']<=now+ahead:
                        x=L[i]; i+=1
                        if not x['eo']: return None
                        keep=1-x['ab']/x['amt']; sh=share(per,r,g,x['t'],now,x['sp'],x['sch'],x['sp'] in AREA); passing|=sh<1; n+=1
                        a+=x['eo']*keep; c+=x['en']*sh*keep; v+=x['amt']*keep/x['sh']*sh       # real, with only what stands now
                    return (a,c,v,passing,n) if n else None
                for i,x in enumerate(L):
                    now=x['t']-300; w=win(now)
                    if not w or not x['hp']: continue
                    h=x['hp']; q=('stands' if w[3] else 'none'); f=.1*x['mx']; tr=h-w[2]<f
                    J[(ro,q)][('before',h-w[0]<f,tr)]+=1; J[(ro,q)][('after',h-w[1]<f,tr)]+=1
                for t,sp in dec[(r,g)]:
                    other=[z for z in per.get((r,g),()) if z[0]<t-200 and z[1]>t and z[2]!=sp and z[2]!=386208]
                    if not other: S[ro]['first']+=1; continue
                    w=win(t,6000 if sp!='potion' else 2500); i=bisect.bisect_left(T,t)
                    if not w or i>=len(L): S[ro]['second, no hit followed']+=1; continue
                    h=L[i]['hp'] or L[i]['mx']; f=.1*L[i]['mx']; b_,a_,v_=(h-w[j]<f for j in range(3))
                    S[ro]['second']+=1; S[ro][f"second: deadly before {'yes' if b_ else 'no'}, after {'yes' if a_ else 'no'}, real {'yes' if v_ else 'no'}"]+=1
        print('\n==',nm,'| deaths by a hit',dict(dead)); B.sort(); print(f"store before/after per learned key ({len(B)}): median {med(B):.3f}, 10th percentile {B[len(B)//10]:.3f}, lowest {B[0]:.3f}, under 0.95: {sum(x<.95 for x in B)}")
        print('estimate over the landed hit, median (share of hits over 1.3 times): role, a passing reduction, hits, before, after')
        for k in sorted(E): L=E[k]; print(f"  {k[0]:7s}{k[1]:7s}{len(L):6d}  {med([a for a,_ in L]):.2f} ({sum(a>1.3 for a,_ in L)/len(L):.0%})  {med([c for _,c in L]):.2f} ({sum(c>1.3 for _,c in L)/len(L):.0%})")
        print('2.5 s windows judged deadly (below 10 percent left): role, a reduction stands, windows, really deadly | wrongly deadly before, after | missed before, after')
        for k in sorted(J):
            c=J[k]; n=sum(v for q,v in c.items() if q[0]=='before'); print(f"  {k[0]:7s}{k[1]:7s}{n:6d}{sum(v for q,v in c.items() if q[0]=='before' and q[2]):5d} |{c[('before',True,False)]:5d}{c[('after',True,False)]:5d} |{c[('before',False,True)]:5d}{c[('after',False,True)]:5d}")
        print('protections cast on the projection or drunk, while another stood')
        for k in sorted(S): print('  ',k,dict(sorted(S[k].items())))
