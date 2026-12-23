import sys,json,glob,subprocess,os
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import wcl
rt=os.environ.get('RUNTIME_ROOT','/home/accoleon/wowmidnight-runtime')
w=wcl.GuardedWcl(rt+'/cache/warcraftlogs')
out=json.loads(subprocess.run(['dev-tools/wowdb2/bin/wowdb2','--json','find','Mount','--limit','5000'],capture_output=True,text=True).stdout or '[]') if not os.path.exists('/tmp/pv/mounts.json') else json.load(open('/tmp/pv/mounts.json'))
json.dump(out,open('/tmp/pv/mounts.json','w'))
rows=out if isinstance(out,list) else out.get('rows',out.get('matches',[]))
M={r['SourceSpellID']:r.get('Name') for r in rows}
print(len(M),'mount spells')
res={}
for f in sorted(glob.glob('docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f)); x=d.get('wcl') or {}
    if x.get('status')!='matched': print(d['run_id'],'no log'); continue
    q='{reportData{report(code:"%s"){b:table(dataType:Buffs,fightIDs:[%d]) c:table(dataType:Casts,fightIDs:[%d],viewBy:Ability) d:table(dataType:Deaths,fightIDs:[%d]) p:playerDetails(fightIDs:[%d])}}}'%((x['report'],)+(x['fight'],)*4)
    try: r=w.query(q)['reportData']['report']
    except Exception as e: print(d['run_id'],e); continue
    b=[(a['guid'],a['name'],a.get('totalUses')) for a in r['b']['data']['auras'] if a['guid'] in M]
    c=[(a['guid'],a['name'],a.get('total')) for a in r['c']['data']['entries'] if a['guid'] in M]
    tr=[(a['name'],a.get('totalUses')) for a in r['b']['data']['auras'] if a['guid'] in (783,2645,87840)]
    print(d['run_id'],'+%d'%d['mythic_level'],'%ds'%(d['clear_time_ms']/1000),'deaths',len(r['d']['data']['entries']),'buffs',b,'casts',c,tr)
print(w.points_line())
