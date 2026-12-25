"""ridge.py REPORT.json SETNAME ARCHIVE.sqlite: the ridge of each key from the report's place rows, creature_combat, enemy casts and haste orders."""
import json,sqlite3,sys,re,math,collections
rep,setn,db=sys.argv[1:4]
r=json.load(open(rep)); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
run=c.execute('select max(run_id) from run').fetchone()[0]
guide=open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide').read()
import tomllib
toml=tomllib.load(open('/home/accoleon/wowmidnight/tools/mplus-run/dungeons/den-of-nalorakk.toml','rb'))
RP=next(p for p in toml['place'] if p['name']=='ridge')['pulls']
AV,SQ=241869,250478
def spawns(route):
    out={}
    for m in re.finditer(rf'^route keystone/{re.escape(route)} (\d+) spawn ([\d,]+)',guide,re.M): out[int(m[1])]={int(x) for x in m[2].split(',')}
    return out
start={}
for i,t,p in c.execute("select json_extract(payload,'$.instance_id'),t-json_extract(payload,'$.elapsed_ms'),payload from event where run_id=? and feature='run' and type='keystone' and json_extract(payload,'$.result')='running'",(run,)): start.setdefault(i,t)
keys=r['sets'][setn]['keys']; keys=keys if isinstance(keys,list) else list(keys.values())
for k in keys:
    inst=k['instance']; s0=start[inst]; names={int(a):b for a,b in k['names'].items()}
    pl=next((p for p in k['places'] if p['place']=='ridge'),None)
    if not pl: print(k['key'],k['route'],'ridge not reached; stood',k['place'],'pull',k['last_pull'],'deaths',k['deaths']); continue
    a=pl['start']; b=a+pl['seconds']
    mine=set().union(*[spawns(k['route']).get(n,set()) for n in RP[k['route']]])
    sp=dict(c.execute("select json_extract(payload,'$.guid'),json_extract(payload,'$.spawn_id') from event where run_id=? and feature='pull' and type='engaged' and json_extract(payload,'$.instance_id')=?",(run,inst)))
    cc=[((x-s0)/1000,((y or 1<<60)-s0)/1000,e,sp.get(g,0),n,by) for x,y,e,g,n,by in c.execute("select begin_ms,end_ms,u.entry,u.guid,u.name,end_by from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=?",(run,inst))]
    real=[x for x in cc if x[2]!=246591 and x[3]]
    at=lambda t:[x for x in real if x[0]<=t<x[1]]
    left=[x for x in at(a+0.5) if x[3] not in mine]
    most=max((len({x[3] for x in at(t)}),t) for t in range(int(a),int(b)+1))
    av=[(round(x[0]),round(min(x[1],b)-x[0]),x[5]) for x in cc if x[2]==AV and x[3] in mine]
    squ=[(round(x[0]),round(min(x[1],9999)-x[0]),x[5]) for x in cc if x[2]==SQ]
    casts=collections.Counter()
    for t,e,s in c.execute("select t,json_extract(payload,'$.caster_entry'),json_extract(payload,'$.spell') from event where run_id=? and feature='timeline' and type='enemy_cast_begin' and json_extract(payload,'$.instance_id')=? and t between ? and ?",(run,inst,s0+a*1000,s0+b*1000)): casts[(e,s)]+=1
    g=[x[0] for x in c.execute("select distinct e.guid from event e where run_id=? and feature='run' and type='keystone_forces' and json_extract(payload,'$.instance_id')=?",(run,inst))]
    hs=[]
    for t,p in c.execute("select t,payload from event where run_id=? and feature='controller' and type='order' and json_extract(payload,'$.kind')='lust' and json_extract(payload,'$.state') in ('fired','landed') and guid in (select guid from bot where substr(name,-2)=?)",(run,k['key'])): hs.append(round((t-s0)/1000))
    print(f"{k['key']} {k['route']} {k['result']} ridge {a:.0f}-{b:.0f} ({b-a:.0f}s, fin {pl['finished']}) left {len(left)} {dict(collections.Counter(x[4] for x in left))} most {most[0]}@{most[1]-a:+.0f} | haste {sorted(set(hs))} | Avatar {av} | Squall {squ} | casts {[(names.get(e,e),s,n) for (e,s),n in casts.most_common(8)]} | dmg {sum(p['damage'] for p in k['phases'] if p['place']=='ridge')/1e6:.0f}M | deaths {[(round(d['t']),d['member'].split('-')[-1],d['killer'],d['alive'],'W' if d['wipe'] else '') for d in k['deaths_list'] if d['place']=='ridge']} forces {k['forces']}")
