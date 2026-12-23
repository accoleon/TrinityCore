import json,collections as C,statistics as st,sqlite3
M=json.load(open('more.json')); R=json.load(open('retail.json')); O=json.load(open('ours.json'))
print('one', M['nMqTCFLx9XH31vG6']['heals'][:2])
lvl=lambda k:1+round((1.07**(min(k,10)-1)*1.1**max(k-10,0)-1)*100)/100
HP=C.defaultdict(C.Counter)
for x in R['units']: 
    if x['maxhp']: HP[x['level']][x['entry']]=max(HP[x['level']][x['entry']],x['maxhp'])
print('RETAIL')
tot=C.Counter()
for c,o in M.items():
    if not o.get('heals'): continue
    npc=o['npc']; t=C.Counter(); n=C.Counter(); per=C.defaultdict(list); tg=C.defaultdict(set); over=C.Counter()
    for e in o['heals']:
        if e['type']!='heal': continue
        s=npc.get(str(e.get('sourceID'))); d=npc.get(str(e.get('targetID')))
        k=(s,e['abilityGameID']); t[k]+=e['amount']; n[k]+=1; over[k]+=e.get('overheal',0)
        if d and HP[o['level']][d]: per[k].append((e['amount']+e.get('overheal',0))/HP[o['level']][d])
    print(o['level'],c,[(k,n[k],round(v/1e6,1),round(over[k]/1e6,1),round(100*st.median(per[k]),2) if per[k] else None) for k,v in t.most_common(7)])
