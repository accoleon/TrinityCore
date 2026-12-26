"""Every aura an area trigger script takes off a unit in OnUnitExit / OnRemove, with its duration, school and effects from the client data: exit_auras.py TREE DBC"""
import re,sys,glob,os,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import DB2
tree,dbc=sys.argv[1:3]
O=lambda t:DB2.open(t,dbc)
names={r.id:r['Name'] for r in O('SpellName').records}
dur={r.id:r.as_dict() for r in O('SpellDuration').records}
misc={}
for r in O('SpellMisc').records: misc.setdefault(r.parent_id,r.as_dict())
eff=collections.defaultdict(list)
for r in O('SpellEffect').records:
    if r['EffectAura']: eff[r.parent_id].append((r['EffectAura'],r['EffectBasePoints']))
AT=re.compile(r'(?:struct|class)\s+(\w+)\s*(?:final)?\s*:\s*(?:public\s+)?AreaTriggerAI')
for f in sorted(glob.glob(tree+'/src/server/scripts/**/*.cpp',recursive=True)):
    s=open(f,errors='replace').read()
    if 'AreaTriggerAI' not in s: continue
    con={}
    for n,v in re.findall(r'(\w+)\s*=\s*(\d{4,8})\b',s): con[n]=int(v)
    for h in glob.glob(os.path.dirname(f)+'/*.h'):
        for n,v in re.findall(r'(\w+)\s*=\s*(\d{4,8})\b',open(h,errors='replace').read()): con.setdefault(n,int(v))
    ms=list(AT.finditer(s))
    for i,m in enumerate(ms):
        a=m.end(); e=re.compile(r'^\s{0,4}\};',re.M).search(s,a); body=s[a:e.start() if e else len(s)]
        for c in re.finditer(r'(->|\.)(RemoveAurasDueToSpell|RemoveAura|RemoveOwnedAura)\(([^;]*)\);',body):
            arg=c[3].split(',')[0].strip(); k=arg.split('::')[-1]; sid=con.get(k)
            line=s[:a+c.start()].count('\n')+1
            x=misc.get(sid,{}); d=dur.get(x.get('DurationIndex'),{})
            print(os.path.relpath(f,tree+'/src/server/scripts'),line,m[1],c[2],arg,sid,names.get(sid),'duration_ms',d.get('Duration',list(d.values())[1:2] or 'none'),'school',x.get('SchoolMask'),'auras',eff.get(sid),sep=' | ')
