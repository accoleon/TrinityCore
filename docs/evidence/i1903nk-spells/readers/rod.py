from split import *
from collections import Counter
# a rod's amount against 8 and 10 percent of the sum of the shaman's lightning hits in the 250 ms before it, for each rod burst with one equal amount
def run(o,m,N,lab):
    src={'Chain Lightning','Lightning Bolt','Tempest','Chain Lightning (Ride the Lightning)'}
    H=[h for h in o['hits'] if h[1]==m]; r=[]
    rods=[h for h in H if h[2]==197568]; i=0
    while i<len(rods):
        j=i
        while j<len(rods) and rods[j][0]-rods[i][0]<.03: j+=1
        am=Counter(x[3] for x in rods[i:j]).most_common(1)[0][0]
        for name in src:
            g=[h for h in H if nm(h[2],N)==name and 0.05<=rods[i][0]-h[0]<=.3]
            if g and len({round(h[0],1) for h in g})==1: r.append(round(100*am/sum(h[3] for h in g),1))
        i=j
    c=Counter(r); near=lambda x:sum(v for k,v in c.items() if abs(k-x)<=.2)
    print(lab,'bursts matched',len(r),'at 8.0 +-0.2:',near(8),'at 10.0 +-0.2:',near(10),c.most_common(6))
R=refside("24953478",hi=1255); m=next(x for x,s in R['members'].items() if s=='Shaman-Enhancement'); run(R,m,R['names'],'log 24953478')
for o in pickle.load(open("/tmp/ng/nk.pk","rb")):
    z=[x for x,s in o['members'].items() if s=='Shaman-Enhancement']
    if z and o['label'] in('aa','af','ak'): run(o,z[0],{},o['label'])
