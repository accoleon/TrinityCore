from split import *
for o in sorted(pickle.load(open("/tmp/ng/new.pk","rb")),key=lambda o:o['label']):
    a=boss0(o['hits']); 
    if o['label']>='aj': print(o['label'],a and round(a,1),a and round(bossend(o['hits']),1),'last hit',round(max(h[0] for h in o['hits']),1),len({h[5] for h in o['hits'] if a and h[0]<a}),'struck before; total boss dmg M',round(sum(h[3] for h in o['hits'] if h[4]==BOSS)/1e6))
