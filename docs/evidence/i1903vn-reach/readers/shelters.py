"""shelters.py ARCHIVE: per storm (seek) of a key the way the tank's shelter was picked, how many damage dealers were sent to another one than the tank's, the seek's lead, and picks with in_time=false."""
from common import *
by={}; n=late=split=0; via=__import__('collections').Counter(); nolead=0
for k in KEYS:
    tk=guids(k,250); cyc={}
    if not tk: continue
    for t,g,p in rows(k,'shelter','target'):
        c=cyc.setdefault(p['cycle'],{}); c[g]=p
    for q,c in cyc.items():
        n+=1; a=c.get(tk[0]); 
        if a: via[a.get('via','none')]+=1
        if a and a.get('index',-1)>=0:
            o=[g for g,p in c.items() if g!=tk[0] and p.get('index',-1)>=0 and p['index']!=a['index']]
            if o: split+=1; print(KEYS[k][0],'storm',q,'tank',a['index'],a.get('via'),'others',[(SPEC[MEMBERS[g][2]],c[g]['index'],c[g]['via'],round(c[g]['path_yd']),c[g]['in_time']) for g in o])
        elif a and any(p.get('index',-1)>=0 for p in c.values()): nolead+=1; print(KEYS[k][0],'storm',q,'tank none, others',[(SPEC[MEMBERS[g][2]],p['index'],round(p['path_yd']),p['in_time']) for g,p in c.items() if p.get('index',-1)>=0])
        late+=any(p.get('result')=='picked' and not p.get('in_time') for p in c.values())
print('storms',n,'tank via',dict(via),'with a member in another shelter',split,'tank without one while a member has one',nolead,'with a late walk',late)
