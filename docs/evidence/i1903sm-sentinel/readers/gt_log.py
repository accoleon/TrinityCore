import collections as C,statistics as S
from lg import load,RUNS
def fight(o):
    p=next((p for p in o['rec']['pulls'] if p.get('boss')=='Sentinel of Winter'),None)
    if p: return p['fight_start_s'],p['fight_end_s']
    T=[e['s'] for e in o['ev']['CastsEnemies'] if e['abilityGameID'] in(1235548,1235623,1235783,1235656)]
    T+=[e['s'] for e in o['ev']['DamageDoneFriendlies'] if str(o['act'].get(e['targetID'],'')).find('Sentinel of Winter')>=0]
    return (min(T),max(T)) if T else None
if __name__=='__main__':
    for r in RUNS:
        o=load(r); f=fight(o)
        if not f: print(r,'no fight'); continue
        a,e=f; ev=o['ev']; m=(e-a)/60
        cs=[(round(x['s']-a,1),x['type'],x['sourceID'],x.get('sourceInstance')) for x in ev['CastsEnemies'] if x['abilityGameID']==1235548 and a-1<=x['s']<=e]
        D=[x for x in ev['DamageTakenFriendlies'] if x['abilityGameID']==1235549 and x['type']=='damage' and a<=x['s']<=e]
        ap=C.defaultdict(list)
        for x in ev['DebuffsFriendlies']:
            if x['abilityGameID']==1235549 and a<=x['s']<=e+5: ap[x['targetID']].append((x['s'],x['type']))
        dis=[(round(x['s']-a,1),o['pl'][x['sourceID']]['spec'][:9] if x['sourceID'] in o['pl'] else '?',x['abilityGameID']) for x in ev['DispelsFriendlies'] if x.get('extraAbilityGameID')==1235549 and a<=x['s']<=e+5]
        L=[]
        for t,v in ap.items():
            on=None
            for s,ty in sorted(v):
                if ty=='applydebuff': on=s
                elif ty=='removedebuff' and on is not None:
                    n=[x['s']-on for x in D if x['targetID']==t and on-.1<=x['s']<=s+.15]
                    L.append((round(on-a,1),o['pl'][t]['spec'].split('-')[0][:5]+'-'+o['pl'][t]['spec'].split('-')[-1][:5],round(s-on,1),[round(q,1) for q in n])); on=None
        print('##',r,RUNS[r],'%.0f s'%(e-a),'ticks/min %.1f'%(len(D)/m),'casts',cs)
        print('   dispels',dis)
        for x in sorted(L): print('   ',x)
