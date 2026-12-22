import sqlite3,json,collections,bisect,sys
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
q="select e.run_id,e.guid,e.t,e.type,e.payload from event e where e.type in ('aura','cast_verified') and e.guid in (select distinct guid from encounter_player where spec=103)"
D=collections.defaultdict(lambda:collections.defaultdict(list))
for r,g,t,ty,p in db.execute(q):
    p=json.loads(p)
    if ty=='aura':
        if p['spell']in(1244483,391876) and p['what']in('apply','refresh'): D[r,g][p['spell']].append(t)
        if p['spell']==391882 and p['what']=='remove' and p.get('remove_mode')!=5: D[r,g]['x'].append(t)
    elif p['spell'] in(22568,441591,1079,285381): D[r,g]['f'].append((t-(p.get('read_ms') or 0),p['spell']))
C=collections.Counter()
def after(L,t):
    i=bisect.bisect_left(L,t-60); return i<len(L) and L[i]-t<350
for k,d in D.items():
    for v in d.values(): v.sort()
    for t,s in d['f']:
        f='free' if s in(22568,441591) and any(abs(x-t)<150 for x in d['x']) else 'paid'
        C[f,'n']+=1
        for b in(1244483,391876): C[f,b]+=after(d[b],t)
print(dict(C))
print('--- buff not standing before the finisher, by spell')
rem=collections.defaultdict(list)
for r,g,t,p in db.execute("select e.run_id,e.guid,e.t,e.payload from event e where e.type='aura' and (payload like '%1244483%' or payload like '%391876%')"):
    p=json.loads(p)
    if p['what']=='remove': rem[r,g,p['spell']].append(t)
C=collections.Counter()
for k,d in D.items():
    for t,s in d['f']:
        f='free' if s in(22568,441591) and any(abs(x-t)<150 for x in d['x']) else 'paid'
        for b in (1244483,391876):
            A=d[b];R=rem[k+(b,)]
            la=max([x for x in A if x<t-60] or [0]); lr=max([x for x in R if x<=t] or [0])
            if la>lr: continue
            C[f,s,b,'n']+=1; C[f,s,b,'hit']+=after(A,t)
for (f,s,b,w),n in sorted(C.items()):
    if w=='n': print(f,s,b,C[f,s,b,'hit'],'/',n,round(C[f,s,b,'hit']/n,3))
