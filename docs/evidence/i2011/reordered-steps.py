import subprocess,collections,sys
def q(sql):
    out=subprocess.run(['tools/observe/observe','i2011','db',sql],capture_output=True,text=True,check=True).stdout.splitlines()
    out=[l for l in out if not l.startswith('mysql:')]
    return [dict(zip(out[0].split('\t'),l.split('\t'))) for l in out[1:]] if out else []
rows=q("SELECT s.source,s.guide,s.step_order,s.id,s.action,s.quest_id,s.objective_index,s.bound,s.faction FROM bot_guide_step s JOIN (SELECT DISTINCT source,guide,step_order FROM bot_guide_step WHERE action='turnin') t ON t.source=s.source AND t.guide=s.guide AND t.step_order=s.step_order ORDER BY s.source,s.guide,s.step_order,s.id")
g=collections.OrderedDict()
for r in rows: g.setdefault((r['source'],r['guide'],int(r['step_order'])),[]).append(r)
def groups(l):
    res=[];cur=[]
    for r in l:
        if r['bound']=='1': cur.append(r['id'])
        else:
            if cur: res.append(tuple(cur)); cur=[]
    if cur: res.append(tuple(cur))
    return res
total=0;aff=[];cross=0;changed=[]
for k,l in g.items():
    s=list(l);t=0;moved=[]
    while t<len(s):
        r=s[t]
        if r['action']=='turnin' and r['quest_id']!='NULL':
            i=t+1
            while i<len(s):
                x=s[i]
                if x['quest_id']==r['quest_id']:
                    if x['action']=='accept': break
                    if x['action']!='turnin' and x['objective_index']!='NULL' and int(x['objective_index'])>=1 and not(x['faction']!='Both' and r['faction']!='Both' and x['faction']!=r['faction']):
                        s.insert(t,s.pop(i));t+=1;moved.append(x)
                i+=1
        t+=1
    if not moved: continue
    total+=len(moved);aff.append((k,len(moved)))
    pos={x['id']:n for n,x in enumerate(l)}; npos={x['id']:n for n,x in enumerate(s)}
    for a in l:
        if a['action']=='accept':
            for m in moved:
                if m['quest_id']==a['quest_id'] and (pos[a['id']]<pos[m['id']])!=(npos[a['id']]<npos[m['id']]): cross+=1
    if groups(l)!=groups(s): changed.append((k,groups(l),groups(s),[(x['id'],x['action'],x['quest_id'],x['bound']) for x in s]))
print('rows moved',total,'steps',len(aff),'accept crossings',cross,'by source',collections.Counter(k[0] for k,_ in aff))
for k,n in aff: print(k[0],k[1],k[2],n,sep='\t')
print('--- bound groups changed',len(changed))
for c in changed: print(c[0],c[1],'->',c[2],c[3])
