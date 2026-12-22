import sys; sys.argv=['x','0']
exec(open('/tmp/i1903fr/audit.py').read().split("if __name__")[0])
C=json.load(open('/tmp/i1903fr/casts.json'))
DR={'MOD_DAMAGE_PERCENT_TAKEN','MOD_AOE_DAMAGE_AVOIDANCE','MOD_CREATURE_AOE_DAMAGE_AVOIDANCE','MOD_DAMAGE_DONE_TO_CASTER','MOD_DAMAGE_PERCENT_DONE','MOD_DAMAGE_FROM_CASTER','SPLIT_DAMAGE_PCT','MOD_MECHANIC_DAMAGE_TAKEN_PERCENT'}
K=[('dr',re.compile(r'(damage (they|you|it|he) (take|deal)|damage taken|reduc\w+ (all |the |magic |physical )*damage|damage reduction)',re.I),DR),
('absorb',re.compile(r'absorb',re.I),{'SCHOOL_ABSORB','SCHOOL_HEAL_ABSORB','SCHOOL_ABSORB_OVERKILL','MANA_SHIELD'}),
('heal',re.compile(r'\bheal(s|ing)?\b|restor\w+ .{0,30}health|regenerat',re.I),{'HEAL','HEAL_PCT','HEAL_MAX_HEALTH','PERIODIC_HEAL','OBS_MOD_HEALTH','MOD_REGEN','HEALTH_LEECH','PERIODIC_LEECH','MOD_HEALING_RECEIVED','MOD_HEALING_PCT'}),
('maxhp',re.compile(r'maximum health by',re.I),{'MOD_INCREASE_HEALTH','MOD_INCREASE_HEALTH_PERCENT','MOD_INCREASE_HEALTH_2','MOD_INCREASE_MAX_HEALTH'}),
('avoid',re.compile(r'(dodge|parry|armor) ',re.I),{'MOD_DODGE_PERCENT','MOD_PARRY_PERCENT','MOD_BASE_RESISTANCE_PCT','MOD_RESISTANCE_PCT','MOD_RESISTANCE','MOD_BONUS_ARMOR_PCT','MOD_BONUS_ARMOR'})]
def val(r):
    for k in('EffectBasePoints','BonusCoefficientFromAP','EffectBonusCoefficient'):
        try:
            if r[k]: return True
        except KeyError: pass
    return False
def fx(i,dep=0,seen=None):
    seen=seen if seen is not None else set(); out=collections.defaultdict(bool)
    if i in seen: return out
    seen.add(i)
    for r in E.get(i,[]):
        a=auran.get(r['EffectAura']) if r['EffectAura'] else effn.get(r['Effect'])
        out[a]|=val(r)
        if r['EffectTriggerSpell'] and dep<2:
            for k,v in fx(r['EffectTriggerSpell'],dep+1,seen).items(): out[k]|=v
    return out
res=[]
for i in sorted(map(int,C)):
    s=S.get(i)
    if not s: continue
    d=re.sub(r'\$@spelldesc(\d+)',lambda m:str((S.get(int(m[1])) or {'Field3':''})['Field3']),s['Field3'] or '')
    d0=re.sub(r'\$\?[^\[]*(\[[^\]]*\])+','',d)  # without conditional parts
    d0=re.sub(r'[Dd]eals reduced damage beyond|reduced (damage|healing) beyond','',d0)
    f=fx(i); miss=[k for k,rx,au in K if rx.search(d0) and not any(f.get(a) for a in au)]
    if miss: res.append((i,miss,d0))
for i,m,d in res:
    n=N.get(i)['Name']; e='; '.join(eff(r)[:46] for r in sorted(E[i],key=lambda r:r['EffectIndex']))[:260]
    print(f"{i} {n} [{' '.join(x.split('_')[0] for x in C[str(i)])[:40]}] {'/'.join(m)} | {d[:170].replace(chr(13),' ').replace(chr(10),' ').strip()} | {e} | {','.join(x.replace('spell_','') for x in scr[i])[:150] or '-- NO SCRIPT'}")
print(len(res))
