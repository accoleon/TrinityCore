from split import *
import bisect
exec(open('nk3.py').read().split("D=defaultdict")[0].split("import statistics")[1].join(["import statistics",""]) if 0 else "")
ref=refside("24460440",hi=900); new=pickle.load(open("/tmp/ng/new.pk","rb"))
m=next(a for a,s in ref['members'].items() if s=="Warlock-Demonology")
sp=[(x[0],x[4]) for x in ref['casts'] if x[1]==m and x[4]]
def SP(t): return min(sp,key=lambda v:abs(v[0]-t))[1]
N=ref['names']
ev=[(x[0],'CAST '+nm(x[2],N)) for x in ref['casts'] if x[1]==m and nm(x[2],N) in('Implosion',"Hand of Gul'dan",'Ruination','Call Dreadstalkers','Summon Demonic Tyrant')]
g=[]
for h in ref['hits']:
    if h[1]==m and nm(h[2],N)=='Burning Cleave':
        if g and h[0]-g[-1][0]<.15: g[-1][1].append(h)
        else: g.append((h[0],[h]))
for t,hs in g:
    nc=[h[3] for h in hs if not h[6]]
    if not nc: continue
    n=len(hs); full=max(nc); f=1 if (full/min(nc)>1.12 or n<=8) else (8/n)**.5
    k=full/f/SP(t)/(0.96*1.7*1.2*1.5)
    ev.append((t,f"   BC n={n} full/SP {full/f/SP(t):.2f} stacks~{(k-1)*10:.1f}"))
for t,s in sorted(ev):
    if 40<t<70 or 138<t<163 or 495<t<520: print(f"{t:7.1f} {s}")
print('--implosion hits by cast')
def impl(side,mm):
    c=[x[0] for x in side['casts'] if x[1]==mm and nm(x[2],N)=='Implosion']
    H=[h for h in side['hits'] if h[1]==mm and nm(h[2],N)=='Implosion']
    for t in c[:12]:
        z=[h for h in H if t-.2<=h[0]<t+2.5]; print(round(t,1),'hits',len(z),'targets',len({h[5] for h in z}),'per target',round(len(z)/max(1,len({h[5] for h in z})),1))
impl(ref,m)
for o in new:
    if o['label'] in('ac','ai'): print(o['label']); impl(o,next(a for a,s in o['members'].items() if s=="Warlock-Demonology"))
