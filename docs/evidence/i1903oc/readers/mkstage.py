# set.stage of this set from i1903nz's: python3 mkstage.py > set.stage
import re,json,subprocess,pickle,collections as C,sys
from parts import *
T='/home/accoleon/wowmidnight/stacks/active/i1903oc/tree/docs/evidence/i1903nz-ridge/set.stage'
s=open(T).read().split('\n'); parts=[]; cur=[]
for l in s:
    cur.append(l)
    if l.startswith('  cleared '): parts.append(cur); cur=[]
want={'log-23320902':(6,16,23320902),'log-24460440':(5,18,24460440),'log-23351536':(3,21,23351536),'blood':(1,16,26968381),'log-24953478':(1,17,24953478)}
c=pickle.load(open('casts.pkl','rb')); refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
base={}
def cd(sp):
    if sp not in base:
        o=json.loads(subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','--json','find','SpellCooldowns','--where',f'SpellID={sp}'],capture_output=True,text=True).stdout or '[]')
        o=o if isinstance(o,list) else o.get('rows',o.get('matches',[])); rs=[r.get('fields',r) for r in o if not r.get('fields',r).get('DifficultyID')]
        base[sp]=max([max(r['RecoveryTime'],r['CategoryRecoveryTime']) for r in rs] or [0])/1000
    return base[sp]
def left(name,run):
    a=log(name,refs)['b'][2]; x=c[run]; out={}
    for i,(sp,ro) in x['pl'].items():
        L=C.defaultdict(list)
        for t,q,ab,ty,*_ in x['casts']:
            if q==i and ty=='cast': L[ab].append(t)
        o=[]
        for ab,ts in L.items():
            b=[t for t in ts if t<a]
            if not b or cd(ab)<40: continue
            g=[q-p for p,q in zip(ts,ts[1:]) if q-p>3]
            r=round(b[-1]+min(g+[cd(ab)])-a)
            if r>=3: o.append((ab,r,x['ab'].get(ab)))
        out[sp]=sorted(o,key=lambda e:-e[1])
    return out
seen=set(); n=0
for name,(k,pull,run) in want.items():
    p=next(p for p in parts if any(l=='  keystone_route '+name for l in p)); L=left(name,run)
    for j in range(k):
        suf='aeiolu'[j]; txt='\n'.join(p); names=re.findall(r'^bot (\S+)',txt,re.M)
        for nm in names: txt=re.sub(r'\b'+nm+r'\b',nm[:-1]+suf,txt)
        spec={m[0]:m[1]+'-'+m[2] for m in re.findall(r'^bot (\S+) .*?(\w+) (\w+) 90$',txt,re.M)}
        txt=re.sub(r'  cleared \d+',f'  cleared 3207\n  pulls_done {pull}'+''.join(f'\n  cooldown {b} {ab} {r}' for b,sp in spec.items() for ab,r,_ in L[sp]),txt)
        print(txt); n+=1
        if j==0: print(name,L,file=sys.stderr)
