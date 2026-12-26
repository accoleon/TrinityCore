"""Spell names, from the telemetry cache and SpellName; looked up once."""
import json,subprocess,os,atexit
C='/home/accoleon/wowmidnight-runtime/cache/i1903rz/names.json'
names={int(k):v for k,v in json.load(open('/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json')).items()}
if os.path.exists(C): names.update({int(k):v for k,v in json.load(open(C)).items()})
new=[]
def sn(i):
    if not i: return 'melee'
    if i not in names:
        o=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',str(i)],capture_output=True,text=True).stdout
        n=[l.split(None,1)[1].strip() for l in o.splitlines() if l.startswith('Name ')];names[i]=n[0] if n else f'spell {i}';new.append(i)
    return names[i]
atexit.register(lambda: new and json.dump({str(k):v for k,v in names.items()},open(C,'w')))
