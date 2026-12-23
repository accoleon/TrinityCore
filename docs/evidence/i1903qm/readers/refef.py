"""refef.py: the Starvation Effigies of the logged group (nMqTCFLx9XH31vG6#14) against its tank, its Spirit of Hunger and its damage dealers."""
import sys;sys.dont_write_bytecode=True;import os;sys.path.insert(0,os.environ.get('MJ','/tmp/i1903qm/r/docs/evidence/i1903qf/readers'))
import ref,math,bisect
m,r=ref.fight();A,_=r.master();pl=r.players();pos=r.positions();f=lambda e:r.fs(e['timestamp'])-ref.OFF
gid=lambda i:A.get(i,{}).get('gameID')
def at(k,t,tol=6):
    v=pos.get(k)
    if not v:return None
    b=min(v,key=lambda q:abs(q[0]-ref.OFF-t));return (b[2],-b[1]) if abs(b[0]-ref.OFF-t)<=tol else None
key=lambda i,n:f'{i}.{n or 0}'
hits={};death={};dealt={}
for e in r.events('DamageDone'):
    if e.get('type')=='damage' and gid(e.get('targetID')) in(245567,245855) :
        k=key(e['targetID'],e.get('targetInstance'));hits.setdefault(k,[]).append(f(e))
        w=r.owner().get(e.get('sourceID'),e.get('sourceID'));s=pl.get(w,{}).get('spec','?').split('-')[-1];dealt.setdefault(k,{});dealt[k][s]=dealt[k].get(s,0)+e.get('amount',0)
for e in r.events('Deaths','Enemies'):
    if e.get('type')=='death':death[key(e['targetID'],e.get('targetInstance'))]=f(e)
summ={}
for d in('Summons','Casts','Buffs'):
    try:
        for e in r.events(d,'Enemies'):
            if e.get('type')=='summon' and gid(e.get('targetID'))==245567:summ[key(e['targetID'],e.get('targetInstance'))]=f(e)
    except Exception as x:print(d,type(x).__name__)
tank=next(key(i,0) for i,p in pl.items() if p['role']=='tank')
print('spawned',{k:round(v,1) for k,v in summ.items()})
D=lambda a,b:round(math.dist(a,b),1) if a and b else None
for k,h in sorted(hits.items(),key=lambda x:x[1][0]):
    if gid(int(k.split('.')[0]))!=245567:continue
    t=h[0];dead=death.get(k,h[-1]);p=at(k,t,30)
    sp=[(D(at(q,t),p),D(at(q,t),at(tank,t))) for q in hits if gid(int(q.split('.')[0]))==245855 and hits[q][0]-8<=t<=hits[q][-1]+3]
    print(k,'first_hit',round(t,1),'dead',round(dead,1),'yd to tank at hit/mid/dead',D(p,at(tank,t)),D(p,at(tank,(t+dead)/2)),D(p,at(tank,dead)),'spirit(to effigy,to tank)',sp,'dealers',{pl[i]['spec'].split('-')[-1]:D(at(key(i,0),t),p) for i in pl},'dealt',{a:round(b/1e6,2) for a,b in sorted(dealt[k].items(),key=lambda x:-x[1])})
