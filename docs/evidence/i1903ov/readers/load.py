# load.py logs|<archive.sqlite> <run> <out.pkl>: per member of each key the arriving damage before its own defensives, presses, health, enemy casts, healer
import sys,pickle,json,collections as C,sqlite3,re
from defs import *
from concurrent.futures import ProcessPoolExecutor
def before(amount,auras,sch,melee,aoe,school_only=False):
    f=1.
    for a in auras:
        s=AURA.get(a)
        if s and D[s][1]=='share' and D[s][2]<1 and applies(sch,melee,aoe,D[s][3]) and D[s][3]!='melee': f*=1-D[s][2]
        elif a in EXT: f*=1-EXT[a]
    return amount/f
def schools():
    d=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/on.sqlite?mode=ro',uri=True); return dict(d.execute('select spell,max(school) from damage_taken where run_id=4 and spell>0 group by 1'))
def log(key):
    SC=schools()
    import importlib.util,importlib.machinery
    W_='/home/accoleon/wowmidnight/'; sys.path[:0]=[W_+'tools/lib',W_+'tools/mplus-compare']; sys.argv=['x']
    l=importlib.machinery.SourceFileLoader('mc',W_+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
    r=mc.resolve_ref(str(key),mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); act,ab=r.master()
    def sch(q):
        return SC.get(q,1)
    P={g:dict(spec=p['spec'],role=p['role'],H=[],press=[],buff=C.defaultdict(list),maxhp=0,hp=[],heal=[],pos=[]) for g,p in pl.items()}; aoes=set()
    for e in r.events('DamageTaken','Friendlies',check=False):
        g=e.get('targetID')
        if g not in P: continue
        t=r.fs(e['timestamp']); q=e['abilityGameID']; am=e.get('amount',0)+e.get('absorbed',0)
        b=[int(x) for x in (e.get('buffs') or '').split('.') if x]; me=q==1; ao=bool(e.get('isAoE')); 
        if ao: aoes.add(q)
        P[g]['H'].append((t,before(am,b,1 if me else sch(q),me,ao),1 if me else sch(q),me,ao,q,(e.get('sourceID'),e.get('sourceInstance',0)),am,e.get('hitType') in (7,8,9,10,13,14,16)))
        if e.get('maxHitPoints') and e.get('resourceActor')==2: P[g]['maxhp']=max(P[g]['maxhp'],0) or e['maxHitPoints']; P[g]['hp'].append((t,100*e['hitPoints']/e['maxHitPoints']))
    for e in r.events('Casts','Friendlies',check=False):
        g=e.get('sourceID')
        if g in P and e['type']=='cast':
            t=r.fs(e['timestamp'])
            if e['abilityGameID'] in D: P[g]['press'].append((t,e['abilityGameID']))
            if e.get('x') is not None and e.get('resourceActor')==1: P[g]['pos'].append((t,e['x']/100,e['y']/100))
    for e in r.events('Healing','Friendlies',check=False):
        g=e.get('targetID')
        if g in P and e['type']=='heal' and e.get('sourceID') in P and P[e['sourceID']]['role']=='healer' and e['sourceID']!=g: P[g]['heal'].append((r.fs(e['timestamp']),e.get('amount',0)))
    ec=[(r.fs(e['timestamp']),e['abilityGameID'],e['type'],(e.get('sourceID'),e.get('sourceInstance',0))) for e in r.events('Casts','Enemies',check=False)]
    dead=[(r.fs(e['timestamp']),e['targetID']) for e in r.events('Deaths','Friendlies',check=False)]
    return fin(key,'log',P,ec,dead),aoes,{q:(v.get('name') if isinstance(v,dict) else v) for q,v in ab.items()}
GM={}
def fin(key,src,P,ec,dead):
    pool=C.defaultdict(list)
    for p in P.values():
        for x in p['H']:
            if x[1]>0 and not x[8]: pool[p['role'],x[5]].append(x[1])
    GM.clear(); GM.update({k:sorted(v)[len(v)//2] for k,v in pool.items()})
    for g,p in P.items():
        for k in('H','hp','heal','pos'): p[k].sort(key=lambda x:x[0])
        by=C.defaultdict(list)
        for x in p['H']:
            if x[1]>0 and not x[8]: by[x[5]].append(x[1])
        md={k:sorted(v)[len(v)//2] for k,v in by.items()}
        p['H']=[x[:8]+((md.get(x[5],GM.get((p['role'],x[5]),0)) if x[8] else x[1]),) for x in p['H']]
        q=[]; last={}
        for t,s in sorted(p['press']):
            if t>=0 and t-last.get(s,-99)>3: q.append((t,s)); last[s]=t
        p['press']=q; p['buff']=None
    return dict(key=key,src=src,P=P,ec=ec,dead=dead)
SP={71:'Warrior-Arms',250:'DeathKnight-Blood',65:'Paladin-Holy',262:'Shaman-Elemental',261:'Rogue-Subtlety',62:'Mage-Arcane',266:'Warlock-Demonology',268:'Monk-Brewmaster',104:'Druid-Guardian',264:'Shaman-Restoration',257:'Priest-Holy',263:'Shaman-Enhancement',258:'Priest-Shadow'}
def ours(path,rn,aoes):
    d=sqlite3.connect(f'file:{path}?mode=ro',uri=True); out=[]; low={i:l for i,l,g in d.execute('select id,low,guid from unit') if 'Player' in str(g)}
    uid={v:k for k,v in low.items()}
    for ki,inst,rt,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
        P={}; dead=[]; healer=None
        for g,sp,ro in d.execute('select guid,spec,role from keystone_member where keystone_run=?',(ki,)).fetchall():
            p=dict(spec=SP.get(sp,str(sp)),role=ro,H=[],press=[],buff={},maxhp=0,hp=[],heal=[],pos=[]); P[g]=p
            if ro=='healer': healer=g
            for t,r_,a,ov,s,sc,k,hp,mx,ki_,ta,src,oc in d.execute("select t,health_removed,absorbed,overkill,spell,school,kind,hp,max_hp,killed,taken_auras,source,outcome from damage_taken where run_id=? and guid=? and t>? order by t",(rn,g,st)):
                am=(r_ or 0)+(a or 0); me=k=='melee'; b=[int(x) for x in re.findall(r'(\d+):',ta or '')]
                p['H'].append(((t-st)/1000,before(am,b,sc or 1,me,s in aoes),sc or 1,me,s in aoes,s or 0,src,am,oc in ('immune','dodge','parry','miss','reflect','deflect')))
                if mx: p['maxhp']=p['maxhp'] or mx; p['hp'].append(((t-st)/1000,100*(hp or 0)/mx))
                if ki_: dead.append(((t-st)/1000,g))
            a_=[(t,json.loads(x).get('spell')) for t,x in d.execute("select t,payload from event_row where run_id=? and guid=? and t>? and (type='cast_verified' or (feature='timeline' and type='defensive'))",(rn,g,st))]
            a_+=[(t,s) for t,s in d.execute('select t,spec_.spell from member_aura spec_ where run_id=? and guid=? and what=0 and t>? and caster=?',(rn,g,st,uid.get(g,-1)))]
            for t,s in a_:
                s=AURA.get(s,s)
                if s in D: p['press'].append(((t-st)/1000,s))
            p['pos']=[((t-st)/1000,x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t>?',(rn,g,st))]
        if healer:
            for t,tg,ef in d.execute('select t,target,effective from heal_done where run_id=? and guid=? and t>?',(rn,healer,st)):
                g=low.get(tg)
                if g in P and g!=healer: P[g]['heal'].append(((t-st)/1000,ef or 0))
        ec=[((t-st)/1000,json.loads(x).get('spell'),'begincast',0) for t,x in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='enemy_cast_begin' and t>?",(rn,inst,st))]
        out.append(fin((ki,rt),'ours',P,ec,dead))
    return out
if __name__=='__main__':
    if sys.argv[1]=='logs':
        K=sorted(pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl','rb')),key=str); o=[];A=set();N={}
        with ProcessPoolExecutor(12) as p:
            for a,b,n in p.map(log,K): o.append(a); A|=b; N.update(n)
        pickle.dump(o,open('logs.pkl','wb')); pickle.dump((A,N),open('aoes.pkl','wb')); print(len(o),len(A))
    else:
        A,N=pickle.load(open('aoes.pkl','rb')); o=ours(sys.argv[1],int(sys.argv[2]),A); pickle.dump(o,open(sys.argv[3],'wb')); print(len(o),[(x['key'],len(x['dead'])) for x in o])
