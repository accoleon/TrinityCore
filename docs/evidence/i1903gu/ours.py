import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
import pickle
R=[]
for n in PARTIES:
    o=load(n); fd=min([t for t,_ in o.deaths if t>0],default=1e9)
    for e in NAME:
        T,lost,tot=tracks(o,e); G=[g for g in o.entry if o.entry[g]==e]
        for g in G:
            f=o.first[g]; d=o.dead.get(g); tr=[r for r in T.get(g,[]) if r[0]>=f-.3]
            R.append(dict(p=n,e=e,g=g,first=f,dead=d,tr=[r[:6]+(r[6]['s'],r[6]['stand'],r[6]['tank_x'],r[6]['tank_y'],r[6]['tank_moving'],r[6]['far'],r[6]['gate'],r[6]['step'],r[6]['chain']) for r in tr],before=f<fd,fd=fd,ncast=len(o.casts.get((e,int(g.rsplit('-',1)[1],16)),[]))))
        print(n,NAME[e],'spawns hit',len(G),'with a track',len(T),'rows in no track',lost,'of',tot)
pickle.dump(R,open('/tmp/gu/ours.pkl','wb'))
