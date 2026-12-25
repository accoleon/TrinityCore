from split import *
ref=refside("24460440"); new=pickle.load(open("/tmp/ng/new.pk","rb")); old=pickle.load(open("/tmp/ng/ours.pk","rb"))
def rate(o,m,a,n): return sum(h[3] for h in o['hits'] if h[1]==m and a<=h[0]<a+n and h[4]==BOSS)/n/1e3
for lab,n in (('ao',86),('ar',59)):
    o=next(o for o in new if o['label']==lab); print(lab,n,'s from the first hit on the boss')
    for m,s in ref['members'].items():
        g=lambda k:next(x for x,q in k['members'].items() if q==s)
        b=[rate(k,g(k),boss0(k['hits']),n) for k in old if k['label'] in('am','ac','ah')]
        r=rate(ref,m,boss0(ref['hits']),n); a=rate(o,g(o),boss0(o['hits']),n)
        print(f"  {s:20} log {r:5.0f} before {sorted(b)[1]:5.0f} ({sorted(b)[1]/r:.2f}) after {a:5.0f} ({a/r:.2f})")
