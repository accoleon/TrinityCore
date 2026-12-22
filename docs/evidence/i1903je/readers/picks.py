"""picks.py DB RUN SFX FROM TO: the healer's heals with rotation line, target health, projections, and every member's last seen health"""
import sys; sys.path.insert(0,'rd')
from common import *
db,run,pk,s,a,b=sys.argv[1:7]; a=float(a);b=float(b)
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); P=pickle.load(open(pk,'rb'))[s]; T=P['T']; g=P['guid']['healer']
hp=C.defaultdict(list)
for x in P['taken']:
    if x[8] and x[11] is not None: hp[x[1]].append((x[0],round(100*x[11]/x[8])))
for t,f,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(int(run),g,T+a*1000,T+b*1000)):
    d=json.loads(p); q=(t-T)/1000
    if (f,y) in (('heal','cast'),('rotation','cast'),('cooldown','cast'),('rotation','cast_verified'),('consumable','use')):
        L={m[:3]:([v for u,v in hp[m] if u<=q] or [None])[-1] for m in ORDER}
        print(round(q,1),f+'.'+y,{k:d.get(k) for k in('spell','target','now_pct','projected_pct','loss_pct','line','what','band_pct') if d.get(k) is not None},L)
