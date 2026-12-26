# Winter's Shroud: begins, completions, who stopped it; ours by member_aura/telemetry is counted by damage of 1235829
import collections
from logs import load
for r in '22980036 23320902 23351536 24460440 24953478 26019547 26582959 26968381 26976463 27177711'.split():
    o=load(r); pl=o['pl']; b=[e['s'] for e in o['e'] if e.get('abilityGameID')==1235829 and e['type']=='begincast']; h=sorted({round(e['s']) for e in o['e'] if e.get('abilityGameID')==1235829 and e['type']=='damage'})
    k=collections.Counter(pl[e['sourceID']]['spec'].split('-')[1]+'/'+pl[e['sourceID']]['role'] for e in o['e'] if e['type']=='interrupt' and e.get('extraAbilityGameID')==1235829 and e.get('sourceID') in pl)
    print(r,'begun',len(b),'landed',len(h),'kicks',dict(k))
