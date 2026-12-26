# tl.py log RUN A B | ours DB RUNID INST A B : creature lives, members' damage and intake, enemy casts, kicks, deaths in [A,B]
import sys,sqlite3,json,collections as C
from lg import load
def show(L,A,B,members,dd,dt,heal,casts,step=20):
    print('creatures: first s, last s (dead?), place, health M, name'); 
    for l in sorted(L): print('  %6.0f -> %6s %-5s (%.0f,%.0f) %5.1fM %s'%l)
    b=lambda t:int((t-A)//step)
    n=int((B-A)//step)+1
    print('in fight / step',[sum(l[0]<A+(i+1)*step and (l[1] if l[1] else B)>=A+i*step for l in L) for i in range(n)])
    for nm,E in(('damage k/s',dd),('intake k/s',dt),('heal k/s',heal)):
        print(nm); T=C.defaultdict(lambda:[0]*n)
        for t,m,a in E:
            if A<=t<B: T[m][b(t)]+=a
        for m in sorted(T,key=str): print('  %-26s'%members.get(m,m),' '.join('%5.0f'%(v/step/1000) for v in T[m]),'| %.0f'%(sum(T[m])/(B-A)/1000))
        print('  %-26s'%'all',' '.join('%5.0f'%(sum(T[m][i] for m in T)/step/1000) for i in range(n)),'| %.0f'%(sum(map(sum,T.values()))/(B-A)/1000))
    print('enemy casts'); 
    for k,v in casts.items(): print('  ',k,v)
def log(run,A,B,step=20):
    o=load(run); ev=o['ev']; act=o['act']; ab=o['ab']; pl=o['pl']
    nm=lambda i:(act.get(i) or {}).get('name','?'); an=lambda x:(ab.get(x,{}).get('name') if isinstance(ab.get(x),dict) else ab.get(x)) or x
    own=lambda i:i if i in pl else (act.get(i) or {}).get('petOwner')
    U={}
    for e in ev['DamageDone','Friendlies']:
        if e['type']!='damage' or own(e['sourceID']) not in pl: continue
        if e['targetID'] in pl or (act.get(e['targetID']) or {}).get('type')!='NPC': continue
        U.setdefault((e['targetID'],e.get('targetInstance',0)),[]).append(e)
    dead={(e['targetID'],e.get('targetInstance',0)):e['s'] for e in ev['Deaths','Enemies']}
    L=[]
    for k,v in U.items():
        if k not in dead and len(v)<3: continue
        if v[0]['s']<B and (dead.get(k,v[-1]['s'])>=A):
            p=next((e for e in v if 'x' in e and e.get('resourceActor')==2),{}); L.append((v[0]['s'],'%.0f'%dead.get(k,v[-1]['s']),'dead' if k in dead else 'last',p.get('x',0)/100,p.get('y',0)/100,p.get('maxHitPoints',0)/1e6,nm(k[0])))
    L=[(a,float(b),c,d,e,f,g) for a,b,c,d,e,f,g in L]
    dd=[(e['s'],own(e['sourceID']),e.get('amount',0)+e.get('absorbed',0)) for v in U.values() for e in v]
    dt=[(e['s'],e['targetID'],e.get('amount',0)+e.get('absorbed',0)) for e in ev['DamageTaken','Friendlies'] if e['type']=='damage' and e['targetID'] in pl]
    hl=[(e['s'],own(e['sourceID']),e.get('amount',0)) for e in ev['Healing','Friendlies'] if e['type'] in('heal','absorbed') and own(e.get('sourceID')) in pl and e['targetID'] in pl]
    c=C.defaultdict(C.Counter)
    for e in ev['Casts','Enemies']:
        if A<=e['s']<B: c[nm(e['sourceID']),an(e['abilityGameID']),e['abilityGameID']][e['type']]+=1
    for e in ev['Interrupts','Friendlies']:
        if A<=e['s']<B and e['type']=='interrupt': c[nm(e['targetID']),an(e.get('extraAbilityGameID')),e.get('extraAbilityGameID')]['kicked']+=1
    show(L,A,B,{i:p['spec'] for i,p in pl.items()},dd,dt,hl,c,step)
def ours(db,run,inst,A,B,step=20):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); kr,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()
    M={g:str(s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(kr,))}
    f=lambda t:(t-st)/1000 if t else None
    L=[(f(a),f(b),(e or '')[:5],x,y,(h or 0)/1e6,'%s [%s] %s %s'%(n,g.split('-')[-1],r or '',bh)) for a,b,e,x,y,h,n,g,r,bh in d.execute("select begin_ms,end_ms,end_by,begin_x,begin_y,max_hp,name,guid,reason,round(end_hp*100.0/max_hp)||'%' from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=?",(run,inst)) if f(a)<B and (not b or f(b)>=A)]
    q=(run,inst,st+A*1000,st+B*1000)
    dd=[(f(t),g,a or 0) for t,g,a in d.execute("select d.t,d.guid,amount from damage_done d join unit u on u.id=d.target where run_id=? and instance_id=? and t between ? and ? and u.guid like 'Creature%'",q)]
    dt=[(f(t),g,(a or 0)+(b or 0)) for t,g,a,b in d.execute("select t,guid,health_removed,absorbed from damage_taken where run_id=? and instance_id=? and t between ? and ?",q)]
    hl=[(f(t),g,(a or 0)) for t,g,a in d.execute("select t,guid,effective from heal_done where run_id=? and instance_id=? and t between ? and ?",q)]
    c=C.defaultdict(C.Counter)
    for ty,p in d.execute("select type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature='timeline' and type in('enemy_cast_begin','enemy_cast','enemy_cast_end')",q):
        j=json.loads(p); c[j.get('source') or j.get('caster') or j.get('name'),j.get('spell_name') or '',j.get('spell')][ty.replace('enemy_','')+(':'+str(j.get('result') or j.get('outcome') or j.get('how') or '') if ty=='enemy_cast_end' else '')]+=1
    show(L,A,B,M,dd,dt,hl,c,step)
    print('deaths',[(round(f(t)),M.get(g),s) for t,g,s in d.execute("select t,guid,spell from damage_taken where killed=1 and run_id=? and instance_id=? and t between ? and ?",q)])
if __name__=='__main__':
    a=sys.argv
    if a[1]=='log': log(int(a[2]),float(a[3]),float(a[4]),float(a[5]) if len(a)>5 else 20)
    else: ours(a[2],int(a[3]),int(a[4]),float(a[5]),float(a[6]),float(a[7]) if len(a)>7 else 20)
