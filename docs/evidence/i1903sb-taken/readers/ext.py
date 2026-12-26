"""ext.py: writes ext.pkl: the first gather of every stored +20 log with these creatures and of every key of route log-24460440, in one form."""
import sys,json,glob,pickle,sqlite3,collections as C,importlib.machinery,importlib.util
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
ROLE={'Monk-Brewmaster':'Tank','Druid-Guardian':'Tank','DemonHunter-Vengeance':'Tank','Paladin-Holy':'Healer','Priest-Holy':'Healer','Shaman-Restoration':'Healer'}
SP={268:'Brewmaster',62:'Arcane',65:'Holy',266:'Demonology',261:'Subtlety'}
out=[]
def logs():
    l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); M=importlib.util.module_from_spec(s); sys.modules['mc']=M; l.exec_module(M)
    cache=M.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
    for run in ('24460440','22537757','23320902','23351536','24953478','27648502'):
        R=M.resolve_ref(run,cache); pl=R.players(); act,ab=R.master()
        nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or str(a)
        an=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(act.get(a)) or str(a)
        who={g:(ROLE.get(pl[g]['spec'],pl[g]['spec'].split('-')[1])) for g in pl}
        T={};L={}
        D=[]
        for e in R.events('DamageDone','Friendlies',check=False):
            if e['type']!='damage' or e.get('targetID') in pl: continue
            t=R.fs(e['timestamp']); k=(e['targetID'],e.get('targetInstance') or 1); T.setdefault(k,t); L[k]=t
            D.append((t,e.get('amount',0)+(e.get('absorbed') or 0)))
        first={k for k in T if T[k]<60 and 'Effigy' not in an(k[0])}
        end=max(L[k] for k in first)
        tk=[]
        for e in R.events('DamageTaken','Friendlies',check=False):
            g=e.get('targetID')
            if g not in pl or e['type']!='damage': continue
            t=R.fs(e['timestamp'])
            if t>end+1: continue
            tk.append((t,who[g],nm(e['abilityGameID']),an(e.get('sourceID')),e.get('amount',0),e.get('absorbed') or 0,100*e['hitPoints']/e['maxHitPoints'] if e.get('maxHitPoints') else None))
        hl=[]
        for e in R.events('Healing','Friendlies',check=False):
            g=e.get('targetID'); t=R.fs(e['timestamp'])
            if t>end+1 or g not in pl: continue
            hl.append((t,who.get(e.get('sourceID'),'pet'),who[g],nm(e['abilityGameID']),e.get('amount',0),e.get('overheal') or 0,e['type']))
        cs=[(R.fs(e['timestamp']),who[e['sourceID']],e['abilityGameID'],nm(e['abilityGameID']),who.get(e.get('targetID'),'')) for e in R.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID') in pl and R.fs(e['timestamp'])<=end+1]
        out.append(dict(side='log',name=run,start=min(T.values()),end=end,taken=tk,heal=hl,casts=cs,dmg=[x for x in D if x[0]<=end+1],life={an(k[0])+str(k):(T[k],L[k]) for k in first},dead=[]))
        print(run,round(end,1),len(tk),len(hl),flush=True)
def ours(tag,path):
    d=sqlite3.connect(f'file:{path}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    un={r[0]:r[1] for r in d.execute('select id,name from unit')}; low={}
    for k,i,st,rn in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440' and level=20").fetchall():
        who={g:{268:'Tank',65:'Healer'}.get(s,SP.get(s,str(s))) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        nmg={n:who[g] for g,n in d.execute('select guid,name from keystone_member where keystone_run=?',(k,))}
        S=lambda t:(t-st)/1000
        cc=[(u,S(b),S(e) if e else 999) for u,b,e in d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(rn,i,st+60000))]
        life={un[u]+str(u):(b,e) for u,b,e in cc if not any(x in un[u] for x in('Effigy','Treehopper','Past Self','Snake'))}
        dead=[(S(t),who[g]) for t,g in d.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t",(rn,i)) if g in who]
        if not life: continue
        end=max(e for b,e in life.values()); end=min(end,220)
        tk=[(S(t),who[g],'Melee' if not s else str(s),un.get(so,str(so)),hr or 0,(ab or 0),100*hp/m if m else None,kd) for t,g,so,s,hr,ab,sg,hp,m,kd in d.execute('select t,guid,source,spell,health_removed,absorbed,staggered,hp,max_hp,kind from damage_taken where run_id=? and instance_id=? and t between ? and ? order by t',(rn,i,st,st+end*1000+1000)) if g in who]
        hl=[(S(t),who.get(g,'?'),nmg.get(un.get(tg),who.get(tg,un.get(tg,str(tg)))),str(s),ef or 0,(am or 0)-(ef or 0),'heal') for t,g,tg,s,am,ef in d.execute('select t,guid,target,spell,amount,effective from heal_done where run_id=? and instance_id=? and t between ? and ? order by t',(rn,i,st,st+end*1000+1000))]
        cs=[]
        for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='cast_verified' and t between ? and ? order by t",(rn,i,st,st+end*1000+1000)):
            if g in who:
                j=json.loads(p); cs.append((S(t),who[g],j.get('spell'),str(j.get('spell')),who.get(nmg.get(j.get('target')),nmg.get(j.get('target'),''))))
        ms={}
        for t,g,x,y,hp,m,o in d.execute('select t,guid,x,y,hp,max_hp,flags from member_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,i,st,st+end*1000+1000)):
            if g in who: ms.setdefault(who[g],[]).append((S(t),x/100,y/100,100*hp/m if m else 0,o))
        dm=[(S(t),a or 0) for t,a in d.execute('select t,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(rn,i,st,st+end*1000+1000))]
        out.append(dict(side='ours',name=f'{tag}{k}',start=min(b for b,e in life.values()),end=end,taken=tk,heal=hl,casts=cs,dmg=dm,life=life,dead=dead,ms=ms))
        print(tag,k,round(end,1),len(tk),len(hl),dead[:3],flush=True)
if len(sys.argv)<3: logs()
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
for a in (sys.argv[2:] or [f'rt={T}rt.sqlite','rl=rl.sqlite','rm=rm.sqlite',f'ri={T}ri.sqlite',f'rj={T}rj.sqlite',f'qx={T}qx.sqlite',f'qp={T}qp.sqlite']): ours(*a.split('='))
pickle.dump(out,open(sys.argv[1] if len(sys.argv)>1 else 'ext.pkl','wb'))
