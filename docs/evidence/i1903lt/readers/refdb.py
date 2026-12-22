"""refdb.py OUT.sqlite: the damage, healing and cast events of the two logged players (and their summons) of nMqTCFLx9XH31vG6#14."""
import importlib.machinery, importlib.util, json, sqlite3, sys
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
l=importlib.machinery.SourceFileLoader('mc','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); l.exec_module(mc)
cache=mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs') if 1 else None
ref=mc.resolve_ref('nMqTCFLx9XH31vG6#14',cache); print(ref.coverage())
pl,ow=ref.players(),ref.owner(); actors,ab=ref.master()
c=sqlite3.connect(sys.argv[1]); c.execute('create table ev(t real,kind text,who int,spec text,pet int,ab int,name text,tgt text,tnpc int,amount int,unmit int,mit int,absorbed int,over int,hit int,tick int,js text)')
for kind,dt in(('damage','DamageDone'),('heal','Healing'),('cast','Casts')):
    try: E=ref.events(dt,'Friendlies')
    except mc.Fail as e: print(e); E=ref.events(dt,'Friendlies',check=False)
    if kind=='damage' and not E: E=ref.events('DamageTaken','Enemies',check=False)
    for e in E:
        a=e.get('sourceID'); o=a if a in pl else ow.get(a)
        if o is None: continue
        g=e.get('abilityGameID'); T=actors.get(e.get('targetID'),{})
        c.execute('insert into ev values(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)',(ref.fs(e['timestamp']),e['type'],o,pl[o]['spec'],0 if a==o else actors[a].get('gameID',1),g,ab.get(g),f"{e.get('targetID')}.{e.get('targetInstance',0)}",T.get('gameID',0) or 0,e.get('amount'),e.get('unmitigatedAmount'),e.get('mitigated'),e.get('absorbed',0),e.get('overheal',0),e.get('hitType'),int(bool(e.get('tick'))),json.dumps(e)))
c.execute('create index i on ev(spec,kind,ab)'); c.commit()
print({p['spec']:k for k,p in pl.items()}); print(*c.execute('select spec,kind,count(*),min(t),max(t) from ev group by 1,2'),sep='\n')
print(c.execute("select js from ev where spec like 'Death%' and kind='damage' and ab=50842 limit 3").fetchall())
print(c.execute("select js from ev where spec like 'Pal%' and kind='heal' limit 2").fetchall())
