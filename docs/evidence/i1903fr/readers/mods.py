import sys; ARGV_=sys.argv[1:]; sys.argv=['x']
exec(open('/tmp/i1903fr/audit.py').read().split("if __name__")[0])
co=open_table('SpellClassOptions'); fam={r['SpellID']:(r['SpellClassSet'],[r['SpellClassMask%d'%i] if ('SpellClassMask%d'%i) in co.field_names else 0 for i in (1,2,3,4)]) for r in co.records}
lb=collections.defaultdict(set)
for r in open_table('SpellLabel').records: lb[r.parent_id].add(r['LabelID'])
t_names=set(open_table('SpellEffect').field_names)
for t in map(int,ARGV_):
    f,m=fam.get(t,(0,[0]*4)); print('##',t,N.get(t)['Name'],f,m,sorted(lb[t]))
    for sid,rs in E.items():
        for r in rs:
            au=auran.get(r['EffectAura'],'') if r['EffectAura'] else ''
            if 'MODIFIER' not in au: continue
            if 'LABEL' in au: hit=r['EffectMiscValue2'] in lb[t]
            else:
                hit=fam.get(sid,(0,))[0]==f and f and any((r['EffectSpellClassMask%d'%i] if ('EffectSpellClassMask%d'%i) in t_names else 0)&(m[i-1] or 0) for i in (1,2,3,4))
            if hit: print('   ',sid,(N.get(sid) or {'Name':'?'})['Name'],eff(r))
