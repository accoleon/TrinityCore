import pickle,math,json,sqlite3
from collections import Counter
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
# logs: creatures that struck a member with melee (ability 1) or a non-area hit before the stand
sec=0;C=Counter();cr=set()
for g in G:
    if g['side']!='logs': continue
    sec+=g['stand']-g['contact']
    for t,k,on,ab in g['hits']:
        if g['contact']<=t<g['stand'] and k in g['first']:
            C['tank' if on else 'member','melee' if ab==1 else 'spell']+=1
            if not on and ab==1: cr.add((g['id'],k))
print('logs',round(sec),'s',C,'creatures meleeing a member',len(cr))
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/rg.sqlite'; c=sqlite3.connect(f'file:{D}?mode=ro',uri=True)
nm={r[0]:r[1] for r in c.execute('select guid,name from bot')}
sec=0;C=Counter();cr=set(); L=Counter(); allr=0; tools=Counter()
for g in G:
    if g['side']!='ours': continue
    a,b=g['contact'],g['stand']; sec+=b-a
    for u,n in nm.items():
        if n[-2:]!=g['id'] or n[:-2] not in('Kedrel','Braev','Gelvein','Gouglor','Tethou'): continue
        for t,p in c.execute("select t,payload from event where run_id=2 and guid=? and t between ? and ? and feature='damage' and type='taken'",(u,int(a*1000),int(b*1000))):
            d=json.loads(p)
            if d.get('source_guid') in g['first']:
                on=n.startswith('Kedrel'); C['tank' if on else 'member','melee' if d['kind']=='melee' or not d['spell'] else 'spell']+=1
                if not on and not d['spell']: cr.add((g['id'],d['source_guid']))
    gr=[t for t,s,_ in g['casts'] if s==49576]; dc=[t for t,s,_ in g['casts'] if s==56222]
    for t,d in g['sp']:
        if a<=t<b:
            allr+=1; o=d['fighting']-d['on_tank']
            if o>0:
                L['loose rows']+=1; L['creature-rows']+=o
                gd=sum(1 for x in gr if 0<=t-x<20); cd=any(0<=t-x<8 for x in dc)
                L['grip charges spent %d, command down %s'%(min(2,gd),cd)]+=1
print('ours',round(sec),'s',C,'creatures meleeing a member',len(cr)); print(allr,L)
