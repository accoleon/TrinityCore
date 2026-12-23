import refs_lib as R, pickle, json
from collections import defaultdict, Counter
mc,wc=R.mc,R.wc
MAIN=mc.resolve_ref('26968381',wc); SP=mc.Spells(MAIN.master()[1])
TRASH={n for n,v in mc.ref_forces(MAIN)[0].items() if v>0}
def setplayers(rf):
    ac,_=rf.master()
    for n,q in rf.pages.items():
        if 'playerDetails(fightIDs: [%d])'%rf.fight in q and 'dungeonPulls' in q:
            pd=wc.page(n)['data']['reportData']['report']['playerDetails']['data']['playerDetails']
            rf._players={p['id']:dict(name=p['name'],cls=p['type'],spec=(p['type']+'-'+p['specs'][0]['spec']).replace(' ',''),role=mc.wcllib.spec_role((p['type']+'-'+p['specs'][0]['spec']).replace(' ',''))) for l in pd.values() for p in l}
def load(sel):
    if isinstance(sel,dict): rf=mc.RefFight(wc,sel['code'],sel['fight'],sel['start'],sel['end'],sel['record']); setplayers(rf)
    else: rf=mc.resolve_ref(sel,wc)
    return rf
def bosses(rf): return {p['wow_encounter_id']:mc.ref_boss_data(rf,SP,p,TRASH) for p in rf.record['pulls']}
def same_group():
    out={}
    for s in ['26968381','22980036']+pickle.load(open('/tmp/qs/extra.pkl','rb')):
        rf=load(s); out['%s+%d'%(rf.code[:4],rf.record['mythic_level'])]=bosses(rf)
    return out
def as_pull(b):
    dm=defaultdict(lambda:defaultdict(list))
    for n,ss in b['damage'].items():
        for s,l in ss.items(): dm[n][s]=[a for _,a in l]
    return dict(party='ref',level=b['level'],length=b['duration'],casts=defaultdict(list,b['casts']),damage=dm,specs=Counter({'DeathKnight-Blood':1,'Paladin-Holy':1,'Rogue-Subtlety':1,'Shaman-Elemental':1,'Warrior-Arms':1}),result='kill')
SPECS=['DeathKnight-Blood','Paladin-Holy','Rogue-Subtlety','Shaman-Elemental','Warrior-Arms']
def rows(b,pulls,m=None):
    m=m or mc; out={}
    for n in sorted(set(b['casts'])|{x for p in pulls for x in p['casts']}):
        c=m.cast_points(b,n,pulls)
        for k,r in (('count','count_ratio'),('first','first_ratio'),('interval','interval_ratio')):
            if c[k]: out[(b['name'][:8],n,k)]=(c[r],c[k])
    for n in sorted(set(b['damage'])|{x for p in pulls for x in p['damage']}):
        for s,c in m.damage_points(b,n,pulls,SPECS).items(): out[(b['name'][:8],n,s.split('-')[1])]=(c['ratio'],c['verdict'])
    return out
