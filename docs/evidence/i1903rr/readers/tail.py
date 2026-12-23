"""tail.py: every trash fight of five or more creatures: seconds by creatures alive (3+, one or two), what is left at the first second with two or fewer alive after the fight's most, both sides."""
import lib,collections as C,statistics as st,pickle,sys
S=lib.load('S.pkl')
def fights(s):
    """stretches of seconds (gap<=6) with creatures alive, no boss; list of (a,b)"""
    ts=[i for i in range(s.n) if s.alive.get(i) and s.fight[i] and not s.inboss[i]]
    return [(a,b) for a,b in lib.spans(ts,6) if b-a>8]
def info(s):
    tot=C.Counter(); 
    for x in s.s['d']: tot[x[5]]+=x[3]
    out=[]
    for a,b in fights(s):
        al={i:{g for g in s.alive.get(i,()) if tot[g]>1e6} for i in range(a,b+1)}
        ids=set().union(*al.values())
        if len(ids)<5: continue
        out.append((a,b,al,ids))
    return out,tot
if __name__=='__main__':
    H=C.defaultdict(list); left=C.defaultdict(C.Counter); hp=C.defaultdict(list)
    for k,s in S.items():
        F,tot=info(s); tail=C.Counter(); lv=s.s['lv']
        dealt=C.defaultdict(list)
        for x in s.s['d']: dealt[x[5]].append((x[0],x[3]))
        c=C.Counter(); ntail=0
        for a,b,al,ids in F:
            peak=0
            for i in range(a,b+1):
                n=len(al[i]); big=n; peak=max(peak,n)
                q='1-2' if 0<n<3 else '3-4' if 2<n<5 else '5+' if n else '0'
                if peak>=5: c[q]+=1
                else: c['before']+=1
                if peak>=5 and 0<n<3:
                    for g in al[i]: left[k][s.ent[g]]+=1
            # peak-to-2 drops
            pk=0; was=False
            for i in range(a,b+1):
                n=len(al[i]); 
                if n>=5: pk=max(pk,n); was=False
                if pk and 0<n<=2 and not was:
                    was=True; ntail+=1
                    r=[1-sum(v for t,v in dealt[g] if t<i)/tot[g] for g in al[i] if g in s.kill]
                    hp[k]+=r; pk=0
        H[k]=c
        print(k,lv,'fights',len(F),dict(c),'tails',ntail,'health left of what is left: median %.2f'%st.median(hp[k]) if hp[k] else '', [ (e,n) for e,n in left[k].most_common(7)])
    for nm,ks in (('log24',['26968381']),('log21',['22980036']),('rg20',[k for k in S if k[:3]=='rga']),('rg24',[k for k in S if k[:3]=='rgb']),('qz20',[k for k in S if k[:3]=='qza']),('qz24',[k for k in S if k[:3]=='qzb'])):
        t=C.Counter(); L=C.Counter()
        for k in ks: t+=H[k]; L+=left[k]
        print(nm,{a:round(b/len(ks)) for a,b in t.items()},'left:',[(e,round(n/len(ks))) for e,n in L.most_common(9)])
