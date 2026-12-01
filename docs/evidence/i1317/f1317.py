import sqlite3,json,collections
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/slice-i1317/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
ev=c.execute("select id,t,feature,type,payload from event where guid=58 and id<=3924 order by id").fetchall()
fights=[];cur=None
for i,t,f,ty,p in ev:
    if f=='rotation' and ty=='engage': cur={'start':i,'t0':t,'casts':collections.Counter(),'att':0};
    if cur is not None:
        d=json.loads(p)
        if f=='rotation' and ty in('cast','cast_verified','cast_unverified') and d.get('spell'): cur['casts'][d['spell']]+=1
        if f=='target' and ty=='decision':
            a=d.get('candidates',{}).get('attackers',0); cur['att']=max(cur['att'],a)
        if f=='rotation' and ty=='fight_end':
            cur['end']=i;cur['res']=d.get('result');cur['entry']=d.get('entry');fights.append(cur);cur=None
tot=collections.Counter()
for fi in fights:
    tot.update(fi['casts'])
    print(fi['start'],fi['end'],fi['entry'],fi['res'],'maxatt',fi['att'],dict(fi['casts']))
print('TOTAL',dict(tot))
