from lib import *
for s,k in KEYS:
    P=load(s,k); tank=next(g for g,m in P['mem'].items() if m=='Blood'); c=C.Counter(); t=C.Counter()
    for e in P['ev']:
        if e[1]==tank and e[2]=='rotation' and e[3]=='cast' and e[4].get('spell') in(49576,108199): c[e[4]['spell']]+=1; t[e[4].get('target_name') or e[4].get('target') or e[4].get('target_entry'),e[4].get('site','')]+=1
        if e[1]==tank and e[2]=='cooldown' and e[3]=='cast' and e[4].get('spell') in(49576,108199): c['cd',e[4]['spell']]+=1
    print(s,k,dict(c),t.most_common(4))
P=load('qr','ac')
seen=0
for e in P['ev']:
    if '49576' in str(e[4]) or '108199' in str(e[4]) or 'Death Grip' in str(e[4]):
        print(round(e[0],1),P['mem'].get(e[1]),e[2],e[3],str(e[4])[:260]); seen+=1
        if seen>12: break
