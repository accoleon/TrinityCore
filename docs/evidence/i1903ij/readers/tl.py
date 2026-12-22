# tl.py FILE WIN FROM TO : timeline of one carry, tank/members positions and yards, who was hit by each creature per second, heals
import sqlite3,sys,json,collections as C,math
f,w,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f); t0,tank,ar,pl=c.execute("select t,tank,arch,payload from win where id=?",(w,)).fetchone()
nm={g:n for g,n in c.execute("select guid,name from nm where arch=?",(ar,))}
SP={'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
s=lambda g:SP.get(nm.get(g,'?')[:4],nm.get(g,'?'))
sn=lambda n:SP.get(n[:4],n[:14])
pos={};lines=C.defaultdict(list);tk=C.defaultdict(lambda:C.defaultdict(C.Counter));heal=C.defaultdict(C.Counter);dmg=C.defaultdict(C.Counter);P=C.defaultdict(dict);hp=C.defaultdict(dict)
for t,g,ft,ty,x,y,z,p in c.execute("select t,guid,feature,type,x,y,z,payload from ev where win=? and feature not like 'W:%' and feature not in('KEY') order by t",(w,)):
    r=(t-t0)/1000
    if not a<=r<=b: continue
    k=int(r//1)
    if x: P[k][s(g)]=(x,y)
    k2=ft+'.'+ty
    if k2=='damage.taken':
        d=json.loads(p)
        hp[k][s(g)]=round(100*d['hp']/d['max_hp'])
        if d.get('source_entry'): tk[k][s(g)][d.get('source','?')[:12]+'#'+d.get('source_guid','')[-3:]]+=d['health_removed']+d['absorbed']
    elif k2=='heal.done':
        d=json.loads(p); heal[k][s(g)]+=d['effective']
    elif k2=='damage.done':
        d=json.loads(p); dmg[k][s(g)]+=d['amount']
    elif k2 in('pull.carry','pull.chain','pull.engaged','pull.walk_plan','death.died','pull.kill','wipe.wipe','pull.prepull','controller.pull_walk','pull.leg','rotation.cast') or ft in('walk',):
        d=json.loads(p)
        for q in('group','instance_id','guid','map','instance','npc_level','level','pull_n'): d.pop(q,None)
        if k2=='rotation.cast' and d.get('what')=='unshift': continue
        lines[k].append(f"   {r:6.1f} {s(g)} {k2} {json.dumps(d)[:330]}")
for k in range(int(a),int(b)):
    tp=P[k].get('Brew') or pos.get('Brew')
    for m,v in P[k].items(): pos[m]=v
    tp=pos.get('Brew')
    ds=' '.join(f"{m}:{math.dist(pos[m],tp):.0f}" for m in pos if tp and m!='Brew')
    ta=' | '.join(m+'<'+','.join(f"{q}:{v//1000}k" for q,v in q0.items()) for m,q0 in tk[k].items())
    print(f"{k:4d} T{tuple(map(round,tp)) if tp else ''} {ds} hp{dict(hp[k])} D{{{' '.join(f'{m}:{v//1000}' for m,v in dmg[k].items())}}} H{{{' '.join(f'{m}:{v//1000}' for m,v in heal[k].items())}}} {ta}")
    for l in lines[k]: print(l)
