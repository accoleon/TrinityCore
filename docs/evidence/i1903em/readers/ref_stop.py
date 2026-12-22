"""Can an Effigy's cast be stopped? Per logged Effigy cast begun: finished, or the Effigy dead / gone within 6.3 s, or neither (stopped); interrupts and
crowd control events on Effigies; then what members lose: max health at Feasts is in ref-state of i1903ef. Plus the remaining dispels of 1238801."""
from lib import *
k=Counter();intr=Counter();cc=Counter();disp=[];stk=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x); act,ab=r.master(); pl=r.players()
    E={a for a,v in act.items() if v.get('gameID')==245567}
    ca=r.events("Casts","Enemies",check=False); dE=r.events("Deaths","Enemies",check=False); de=r.events("DamageTaken","Enemies",check=False)
    dead={(e.get('targetInstance') or 1):e['timestamp'] for e in dE if e.get('targetID') in E}
    last=defaultdict(int)
    for e in de:
        if e.get('targetID') in E: last[e.get('targetInstance') or 1]=max(last[e.get('targetInstance') or 1],e['timestamp'])
    B=[e for e in ca if e.get('sourceID') in E and e['type']=='begincast']; C=[e for e in ca if e.get('sourceID') in E and e['type']=='cast']
    for b in B:
        i=b.get('sourceInstance') or 1; t=b['timestamp']
        if any((c.get('sourceInstance') or 1)==i and 0<c['timestamp']-t<6300 for c in C): k['finished']+=1
        elif i in dead and dead[i]-t<6300: k['dead first']+=1
        elif last[i]-t<6300: k['gone (no later hit)']+=1
        else: k['stopped']+=1; print('stopped',x,i,round(r.fs(t),1))
    for kind in('Interrupts','Dispels','Debuffs'):
        for hos in('Enemies','Friendlies'):
            try: ev=r.events(kind,hos,check=False)
            except Exception: continue
            for e in ev:
                if e.get('targetID') in E: intr[(kind,ab.get(e.get('abilityGameID')),e['type'])]+=1
                if e.get('extraAbilityGameID')==1238801 and kind!='Interrupts': disp.append((x,'+%d'%lv,round(r.fs(e['timestamp']),1),ab.get(e.get('abilityGameID'))))
                if e.get('extraAbilityGameID')==1238801 and kind=='Interrupts': intr[('interrupt of the cast',ab.get(e.get('abilityGameID')))]+=1
print(k); print('events on Effigies',intr.most_common(15)); print('dispels of 1238801',len(set(disp)),Counter(d[1] for d in set(disp)))
