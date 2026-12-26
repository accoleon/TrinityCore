import importlib.util,importlib.machinery,sys,collections as C,glob,re
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
import pickle
K=pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl','rb')); cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
for key in sorted(K,key=str)[int(sys.argv[1])::int(sys.argv[2])]:
    try:
        r=mc.resolve_ref(str(key),cache); pl=r.players(); act,ab=r.master()
        nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
        CA=[(r.fs(e['timestamp']),e['type'],e.get('sourceInstance',0)) for e in r.events('Casts','Enemies',check=False) if e['abilityGameID']==1238687]
        T=C.defaultdict(set); per=C.defaultdict(C.Counter)
        for e in r.events('DamageTaken','Friendlies',check=False):
            if e['abilityGameID']==1238725 and e.get('targetID') in pl: per[e.get('sourceInstance',0)][round(r.fs(e['timestamp']))]+=1
        stuns=[(r.fs(e['timestamp']),nm(e['abilityGameID']),e.get('targetInstance',0)) for e in r.events('Debuffs','Enemies',check=False) if e['type']=='applydebuff' and act.get(e.get('targetID'),{}).get('name')=='Spirit of Hunger' and nm(e['abilityGameID']) in ('Shockwave','Storm Bolt','Kidney Shot','Leg Sweep','Shadowfury','Capacitor Totem','Static Charge','Mighty Bash','Hammer of Justice','Cheap Shot','Chaos Nova','Axe Toss','Holy Word: Chastise','Psychic Scream','Incapacitating Roar','Asphyxiate','War Stomp','Blinding Sleet','Dragon\'s Breath','Gouge','Thunderstorm','Typhoon','Gorefiend\'s Grasp','Imprison','Fear','Cyclone','Polymorph','Freezing Trap','Blinding Light','Paralysis','Quaking Palm')]
        intr=[(round(r.fs(e['timestamp']),1),nm(e['abilityGameID'])) for e in r.events('Interrupts','Friendlies',check=False) if e.get('extraAbilityGameID')==1238687]
        casts=[(round(t),i) for t,ty,i in CA if ty=='cast']
        n=[]
        for t,i in casts: n.append((t,i,len({q for q in per[i] if t-1<=q<=t+7})))
        print(key,[p['spec'].split('-')[-1] for p in pl.values()],'feast (t,inst,ticks)',n,'stuns',[(round(t,1),a,i) for t,a,i in stuns],'interrupts',intr)
    except Exception as x: print(key,repr(x)[:200])
