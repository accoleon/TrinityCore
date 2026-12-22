"""The spells whose summon or missile ring the CalcRadius fix moves out to RadiusMin, among the spells this project scripts for Den of Nalorakk (7-digit ids in its scripts, SmartAI casts of its spawns)."""
import json,subprocess
from concurrent.futures import ThreadPoolExecutor
E='/home/accoleon/wowmidnight-runtime/evidence/i1903em/'; R='/home/accoleon/wowmidnight/'; T=R+'stacks/active/i1903em/tree/'
h={x[1]:x for x in json.load(open(E+'radius-effects.json'))}
src=set(subprocess.run(f"rg -o -I -N '\\b1[0-9]{{6}}\\b' {T}src/server/scripts/QuelThalas/DenOfNalorakk | sort -u",shell=True,capture_output=True,text=True).stdout.split())
q=subprocess.run([R+"tools/observe/observe","i1903em","db","--database","world","SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type=11 AND source_type=0 AND entryorguid IN (SELECT DISTINCT id FROM creature WHERE map=2825) AND action_param1>1000000"],capture_output=True,text=True).stdout
ids=sorted(src|{l.strip() for l in q.splitlines() if l.strip().isdigit()})
def f(i):
    o=subprocess.run([R+'dev-tools/wowdb2/bin/wowdb2','find','SpellEffect','--json','--where',f'SpellID={i}'],capture_output=True,text=True).stdout
    try: return [(i,)+tuple(h[e['ID']][2:]) for e in json.loads(o or '[]') if e['ID'] in h]
    except Exception: return []
with ThreadPoolExecutor(24) as p: r=[x for v in p.map(f,ids) for x in v]
print(len(ids),'spells checked;',len(h),'effects in the client data have a random destination and a minimum radius; hit (spell, target, min, max):',r)
