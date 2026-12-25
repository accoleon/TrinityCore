# hits at a stacked moment: average number of targets one cast of a spell struck and the amount per target
from split import *
ref=refside("24460440"); new=pickle.load(open("/tmp/ng/new.pk","rb"))
for lab,o in [('log',ref)]+[(x['label'],x) for x in new if x['label'] in('ac','ai','af')]:
    m=next(x for x,q in o['members'].items() if q=='Warlock-Demonology'); a=stack0(o['hits'])
    for name in('Burning Cleave','Wicked Cleave','Mind Sear','Fel Firebolt','Shadow Nova'):
        h=[x for x in o['hits'] if x[1]==m and a<=x[0]<a+60 and nm(x[2],ref['names'])==name]
        if not h: continue
        g=defaultdict(list)
        for x in h: g[(x[2],round(x[0],1))].append(x)
        print(lab,name,Counter(x[2] for x in h),'swings',len(g),'targets/swing',round(len(h)/len(g),1),'nc avg k',round(sum(x[3] for x in h if not x[6])/max(1,sum(1 for x in h if not x[6]))/1e3,1),'M',round(sum(x[3] for x in h)/1e6,1))
