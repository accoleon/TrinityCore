import json,re
h=open('zone.html').read()
i=h.index("template: 'npc', id: 'npcs'"); i=h.index('data: ',i)+6
d,_=json.JSONDecoder().raw_decode(h[i:])
print(len(d), d[0]); json.dump(d,open('npcs.json','w'))
for n in sorted(d,key=lambda n:n['id']): print(n['id'],n['displayName'] if 'displayName' in n else n['name'],'cls',n.get('classification'),'type',n.get('type'),'react',n.get('react'),'lvl',n.get('minlevel'),n.get('maxlevel'),n.get('tag',''), 'boss' if n.get('boss') else '')
