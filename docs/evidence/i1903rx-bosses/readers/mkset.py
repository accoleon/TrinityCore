"""mkset.py > set.stage: seven parties before The Hoardmonger and seven before the Sentinel of Winter, from the latest stage files, with new names and
the cooldowns their logged players have left as that fight begins there, the walk from the entrance added."""
import re,sys,json,subprocess,collections as C
sys.argv=[sys.argv[0]]
from lg import load
E='/home/accoleon/wowmidnight-runtime/evidence/'
def blocks(src):
    parts,cur,party=[],[],False
    for line in open(src).read().split('\n'):
        if party and line and not line.startswith('  '): parts.append(cur); cur,party=[],False
        party=party or line.startswith('party '); cur.append(line)
    parts.append(cur); return parts
P=blocks(E+'i1903rl-stalls/keys/set.stage')+blocks(E+'i1903rm-burst/set.stage')
base={}
def cd(sp):
    if sp not in base:
        o=json.loads(subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','--json','find','SpellCooldowns','--where',f'SpellID={sp}'],capture_output=True,text=True).stdout or '[]')
        o=o if isinstance(o,list) else o.get('rows',o.get('matches',[])); rs=[r.get('fields',r) for r in o if not r.get('fields',r).get('DifficultyID')]
        base[sp]=max([max(r.get('RecoveryTime',0),r.get('CategoryRecoveryTime',0)) for r in rs] or [0])/1000
    return base[sp]
def left(run,at,walk):
    o=load(run); out=C.defaultdict(list); L=C.defaultdict(list)
    for e in o['ev']['CastsFriendlies']:
        if e.get('type')=='cast' and e.get('sourceID') in o['pl']: L[o['pl'][e['sourceID']]['spec'],e['abilityGameID']].append(e['s'])
    for (sp,ab),ts in L.items():
        ts.sort(); b=[t for t in ts if t<at]
        if not b or cd(ab)<40: continue
        gaps=[q-p for p,q in zip(ts,ts[1:]) if q-p>3]; r=round(b[-1]+min(gaps+[cd(ab)])-at)
        if r>=3: out[sp.replace(' ','')].append((ab,r+walk))
    return out
#        log       route          copies pulls_done cleared walk
H=[(24460440,'log-24460440',3,10,'',150),(23320902,'log-23320902',2,10,'',150),(24953478,'log-24953478',1,9,'',150),(23351536,'log-23351536',1,13,'',150)]
S=[(24460440,'log-23320902',3,34,'3207',200),(23320902,'log-23320902',2,34,'3207',200),(24953478,'log-24953478',1,31,'3207',200),(23351536,'log-23351536',1,34,'3207',200)]
n=0
for tag,rows,boss in (('h',H,'The Hoardmonger'),('s',S,'Sentinel of Winter')):
    for run,route,copies,done,cleared,walk in rows:
        p=next(p for p in P if f'  keystone_route log-{run}' in p)
        t='\n'.join(l for l in p if not re.match(r'  (pulls_done|cooldown|cleared|used|keystone_route) ',l))
        t=t[t.index('# stage-library'):] if '# stage-library' in t else t
        t='\n'.join(l for l in t.rstrip('\n').split('\n'))
        at=next(q for q in load(run)['rec']['pulls'] if q.get('boss')==boss)['fight_start_s']
        L=left(run,at,walk); names=re.findall(r'^bot (\S+)',t,re.M); spec={}
        for b in names:
            m=re.search(r'^bot '+b+r' (.*) 90$',t,re.M).group(1).split(); spec[b]=m[-2]+'-'+m[-1]
        keys={k.lower().replace(' ',''):v for k,v in L.items()}
        for b in names:
            if spec[b].lower() not in keys: print('no cooldowns for',b,spec[b],list(keys),file=sys.stderr)
        extra=f'\n  keystone_route {route}'+(f'\n  cleared {cleared}' if cleared else '')+f'\n  pulls_done {done}'+''.join(f'\n  cooldown {b} {ab} {r}' for b in names for ab,r in keys.get(spec[b].lower(),[]))
        for _ in range(copies):
            out=t+extra
            for b in names: out=re.sub(r'\b'+b+r'\b',b[:-2]+'x'+'abcdefghijklmn'[n],out)
            n+=1; print(out+'\n')
