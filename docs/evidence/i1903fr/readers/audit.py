import sys,json,re,subprocess,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import open_table
T='/home/accoleon/wowmidnight/stacks/active/i1903fr/tree/'
auran={int(m[2]):m[1].replace('SPELL_AURA_','') for m in re.finditer(r'(SPELL_AURA_\w+)\s*=\s*(\d+)',open(T+'src/server/game/Spells/Auras/SpellAuraDefines.h').read())}
effn={int(m[2]):m[1].replace('SPELL_EFFECT_','') for m in re.finditer(r'(SPELL_EFFECT_\w+)\s*=\s*(\d+)',open(T+'src/server/game/Miscellaneous/SharedDefines.h').read())}
def q(sql,db='world'):
    r=subprocess.run(['docker','exec','wow-i1903fr-db','mysql','-uroot','-ptrinitycore','-N','-e',sql,db],capture_output=True,text=True); return [l.split('\t') for l in r.stdout.splitlines()]
scr=collections.defaultdict(list)
for a,b in q('select spell_id,ScriptName from spell_script_names'): scr[abs(int(a))].append(b)
lnk=collections.defaultdict(list)
for a,b,c in q('select spell_trigger,spell_effect,type from spell_linked_spell'): lnk[abs(int(a))].append((b,c))
proc={abs(int(a[0])) for a in q('select SpellId from spell_proc')}
src=open(T+'/dev/null').read() if 0 else ''
S=open_table('Spell').by_id; N=open_table('SpellName').by_id
E=collections.defaultdict(list)
t=open_table('SpellEffect')
for r in t.records:
    E[r['SpellID']].append(r)
lab=collections.defaultdict(list)
def num(v): return ('%g'%v) if isinstance(v,float) else str(v)
def eff(r):
    a=auran.get(r['EffectAura'],r['EffectAura']) if r['EffectAura'] else effn.get(r['Effect'],r['Effect'])
    o=f"[{r['EffectIndex']}] {a} {num(r['EffectBasePoints'])}"
    for k,n in(('BonusCoefficientFromAP','AP'),('EffectBonusCoefficient','SP'),('EffectMiscValue1','m'),('EffectMiscValue2','m2'),('EffectTriggerSpell','trig'),('EffectAuraPeriod','per')):
        try: v=r[k]
        except KeyError: continue
        if v: o+=f' {n}{num(v)}'
    if r['DifficultyID']: o+=f" diff{r['DifficultyID']}"
    return o
def show(i,rows=None):
    s=S.get(i) if hasattr(S,'get') else S[i]
    d=re.sub(r'\|c[0-9a-fA-F]{8}|\|r|\|C[0-9A-Fa-f]{8}|\|R','',(s['Field3'] if s else '') or '').replace('\r\n',' '); 
    d=re.sub(r'\$@spelldesc(\d+)',lambda m:'{'+m[1]+': '+str((S.get(int(m[1])) or {'Field3':''})['Field3'])[:500]+'}',d)
    n=N.get(i); print(f"## {i} {n['Name'] if n else '?'}  specs {rows or ''}"); print('  T:',d[:900])
    au=(s['Field4'] if s else '') or ''
    if au: print('  A:',au.replace('\r\n',' ')[:400])
    print('  E:','; '.join(eff(r) for r in sorted(E[i],key=lambda r:(r['DifficultyID'],r['EffectIndex']))))
    print('  S:',scr[i],'linked',lnk[i],'proc' if i in proc else '')
if __name__=='__main__':
    if sys.argv[1:]:
        for i in sys.argv[1:]: show(int(i))
        sys.exit()
    C=json.load(open('/tmp/i1903fr/casts.json'))
    rx=re.compile(r'damage taken|damage you take|absorb|heal|immun|dodg|reduc\w+ (all |the )?(magic |physical )?damage|maximum health|parry|armor|Stagger|cheat|deflect|evade|missing health',re.I)
    k=0
    for i in sorted(map(int,C)):
        s=S.get(i)
        if not s: print('##',i,'no spell'); continue
        d=re.sub(r'\$@spelldesc(\d+)',lambda m:str((S.get(int(m[1])) or {'Field3':''})['Field3']),s['Field3'] or '')
        if rx.search(d) or rx.search(s['Field4'] or ''):
            k+=1; show(i,' '.join(x.split('_')[0] for x in C[str(i)]))
    print(k)
