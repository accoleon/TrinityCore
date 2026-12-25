from split import *
import statistics as st
old=pickle.load(open("/tmp/ng/ours.pk","rb")); new=pickle.load(open("/tmp/ng/new.pk","rb"))
NOCRIT={197568,390287,1276960}
for run in("24953478","24460440"):
    ref=refside(run)
    for spec in sorted(set(ref['members'].values())):
        def cr(o,a,n):
            m=next(x for x,q in o['members'].items() if q==spec); h=[x for x in o['hits'] if x[1]==m and a<=x[0]<a+n and x[2] not in NOCRIT]
            return round(100*sum(x[6] for x in h)/max(1,len(h)))
        S=set(ref['members'].values())
        print(run,f"{spec:20}",'log',cr(ref,stack0(ref['hits']),60),'before',[cr(o,stack0(o['hits']),60) for o in old if set(o['members'].values())==S],'after',[cr(o,stack0(o['hits']),60) for o in new if set(o['members'].values())==S and o['label']<'aj'],'after +60..+120',[cr(o,stack0(o['hits'])+60,60) for o in new if set(o['members'].values())==S and o['label']<'aj'])
# Arcane from the second the mage itself strikes 8 creatures within 2 s
def own(o,m,n=8):
    H=[h for h in o['hits'] if h[1]==m]
    for t in range(0,300):
        if len({h[5] for h in H if t<=h[0]<t+2})>=n and len({h[5] for h in H if t+3<=h[0]<t+6})>=n: return t
for spec,runs in (("Mage-Arcane",("24460440","23351536")),("Shaman-Enhancement",("24953478",)),("Warlock-Demonology",("24460440",))):
    for run in runs:
        ref=refside(run); S=set(ref['members'].values()); g=lambda o:next(x for x,q in o['members'].items() if q==spec)
        def r(o):
            a=own(o,g(o)); 
            return None if a is None else (o.get('label','log'),a,round(sum(h[3] for h in o['hits'] if h[1]==g(o) and a<=h[0]<a+60)/60e3))
        L=r(ref); B=[r(o) for o in old if set(o['members'].values())==S]; A=[r(o) for o in new if set(o['members'].values())==S and o['label']<'aj']
        md=lambda K:st.median([x[2] for x in K if x])/L[2]
        print(spec,run,L,'before',B,round(md(B),2),'after',A,round(md(A),2))
