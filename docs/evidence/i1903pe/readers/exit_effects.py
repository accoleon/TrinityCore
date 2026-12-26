"""Which of the auras an area takes off have no effect a harm immunity leaves in place: exit_effects.py DBC ACTIONS < exit-auras.txt
An effect stays under Anti-Magic Shell when it is no harm (a screen effect 260 is not); then the aura stays applied and RemoveAurasDueToSpell finds it."""
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import DB2
O=lambda t:DB2.open(t,sys.argv[1])
rows=[l.rstrip('\n').split(' | ') for l in sys.stdin]
ids={int(p[5]):f'{p[0].split("/")[-1]}:{p[1]}' for p in rows if p[5].isdigit()}
for l in open(sys.argv[2]):
    p=l.split()
    if len(p)==4 and p[0].isdigit(): ids.setdefault(int(p[2]),f'areatrigger_template_actions {p[0]}')
E=collections.defaultdict(lambda:collections.defaultdict(list)); school={}
for r in O('SpellEffect').records:
    if r.parent_id in ids and r['EffectAura']: E[r.parent_id][r['DifficultyID']].append((r['EffectAura'],round(r['EffectBasePoints'],1),r['ImplicitTarget1'],r['EffectTriggerSpell']))
for r in O('SpellMisc').records:
    if r.parent_id in ids: school[r.parent_id]=r['SchoolMask']
HARM={3,53,301}
def harm(e): return e[0] in HARM or e[2] in (6,15,16,22,25) and e[0] not in () and e[2]!=25 or (e[0] in (33,193,79) and e[1]<0)
for s,w in sorted(ids.items(),key=lambda x:x[1]):
    d=E[s]; full={k for k,v in d.items() if all(harm(e) for e in v)}
    print('REAL' if (school.get(s,0)&126) and not (school.get(s,0)&1) and full else 'no  ',w,s,'school',school.get(s),{k:v for k,v in d.items()})
