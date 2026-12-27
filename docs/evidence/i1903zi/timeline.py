import sqlite3,sys,json,collections
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[4],uri=True)
i=int(sys.argv[1]);a=float(sys.argv[2]);b=float(sys.argv[3])
s0=db.execute('select started_ms from keystone_run where instance_id=? order by id desc',(i,)).fetchone()[0]
mem=dict(db.execute("select distinct m.guid,b.name||'' from member_sample m join bot b using(guid) where instance_id=? and t between ? and ?",(i,s0,s0+60000)))
T0,T1=s0+a*1000,s0+b*1000
cls={g:db.execute('select class from bot where guid=?',(g,)).fetchone()[0] for g in mem}
tk=[g for g in mem if cls[g]==6][0]; hl=[g for g in mem if cls[g]==2][0]
unit={r[0]:r[1:] for r in db.execute('select id,entry,name from unit')}
import subprocess,os
cache='names.json';names=json.load(open(cache)) if os.path.exists(cache) else {}
def nm(s):
    s=str(s)
    if s not in names:
        o=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',s],capture_output=True,text=True).stdout
        names[s]=next((l.split(None,1)[1].strip() for l in o.splitlines() if l.startswith('Name ') and len(l.split(None,1))>1),s)
    return names[s]
out=collections.defaultdict(list)
def sec(t): return int((t-s0)//1000)
hp={}
pos=collections.defaultdict(dict)
for t,g,x,y,h,m,fl in db.execute('select t,guid,x,y,hp,max_hp,flags from member_sample where instance_id=? and t between ? and ?',(i,T0,T1)):
    if m: pos[sec(t)][g]=(x/100,y/100,100*h/m)
dm=collections.defaultdict(lambda:collections.Counter());cnt=collections.Counter();back=collections.Counter();srcs=collections.defaultdict(set);avo=collections.Counter();ab=collections.Counter()
for t,src,sp,k,oc,hr,ab_,mx,fr in db.execute('select t,source,spell,kind,outcome,health_removed,absorbed,max_hp,front from damage_taken where guid=? and t between ? and ?',(tk,T0,T1)):
    s=sec(t)
    if k=='melee':
        srcs[s].add(src)
        if oc!='normal': avo[s]+=1
        else:
            cnt[s]+=1; 
            if fr==0: back[s]+=1
    dm[s]['melee' if k=='melee' else nm(sp)]+=100*(hr or 0)/mx if mx else 0
    ab[s]+=100*(ab_ or 0)/mx if mx else 0
he=collections.defaultdict(collections.Counter)
for t,g,sp,am,eff in db.execute('select t,guid,spell,amount,effective from heal_done where instance_id=? and target in (select id from unit where entry=0 and low=?) and t between ? and ?',(i,tk,T0,T1)):
    he[sec(t)][('' if g==tk else 'H:' if g==hl else 'o:')+nm(sp)]+=eff
mx=db.execute('select max(max_hp) from damage_taken where guid=? and t between ? and ?',(tk,T0,T1)).fetchone()[0]
ev=collections.defaultdict(list)
for t,g,f,ty,p in db.execute("select t,guid,feature,type,payload from event_row where instance_id=? and t between ? and ?",(i,T0,T1)):
    p=json.loads(p); s=sec(t); w=mem.get(g,'?')[:2]
    if g in(tk,hl) and ty=='cast_verified': ev[s].append(('' if g==tk else 'H>')+nm(p['spell'])+('' if g==tk else '@'+str(p.get('target'))[:9]))
    elif ty=='defensive_order': ev[s].append('%s!order(%s)%s'%(w,nm(p.get('spell',0)),p.get('what','')))
    elif ty=='defensive' : ev[s].append('%s*%s'%(w,nm(p['spell'])))
    elif ty=='tank_relief': ev[s].append('RELIEF %s %s %s'%(p.get('answer'),nm(p.get('spell') or 0),p.get('by')))
    elif f=='pull' and ty=='chain' and p.get('result') not in('member_wait','target','walk'): ev[s].append('CH:%s/%s'%(p.get('result'),p.get('why')))
    elif 'external' in ty: ev[s].append('%s ext:%s'%(w,{k:v for k,v in p.items() if k in('spell','result','why','target','what','state')}))
    elif f=='consumable' and g==tk: ev[s].append('cons:'+ty+str({k:p[k] for k in list(p)[:3]}))
    elif f=='shelter' and g==tk: ev[s].append('shelter:'+ty)
AUR={48792,55233,81256,48707,65116,195181,49039,194679,219809,206940,1022,6940,642,633,48743,383269,315341,1252816}
try:
  for t,g,sp,wh,st in db.execute('select t,guid,spell,what,stacks from member_aura where guid=? and t between ? and ?',(tk,T0,T1)):
    if sp==195181 or wh in (1,2,0) and sp in AUR or 'Tomb' in nm(sp) : ev[sec(t)].append('[%s %s x%s]'%({1:'~',0:'+',2:'-'}.get(wh,wh),nm(sp),st))
except Exception as e: print(e)
for s in range(int(a),int(b)+1):
    p=pos.get(s,{})
    if tk in p:
        x,y,h=p[tk]; hd=((p[hl][0]-x)**2+(p[hl][1]-y)**2)**.5 if hl in p else -1
    print('%d hp%3d (%.0f,%.0f) Hd%2d | hit%d back%d avo%d n%d abs%3d | %s | %s | %s'%(s,h,x,y,hd,cnt[s],back[s],avo[s],len(srcs[s]),ab[s],' '.join('%s%d'%(k[:12],v) for k,v in dm[s].most_common(4) if v>=1),' '.join('%s%d'%(k[:14],100*v/mx) for k,v in he[s].most_common(4) if 100*v/mx>=1),'; '.join(dict.fromkeys(ev[s]))[:420]))
json.dump(names,open(cache,'w'))
