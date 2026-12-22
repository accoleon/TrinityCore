import sqlite3,json,collections
d=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903lm/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
nm={s:n for s,n in sqlite3.connect('/home/accoleon/wowmidnight-runtime/tmp-lm/dbc.sqlite').execute('select ID,Name from SpellName')}
run,=d.execute('select max(run_id) from run').fetchone()
R=[(t,n,ty,f,json.loads(p)) for t,n,ty,f,p in d.execute("select t,b.name,type,feature,payload from event e join bot b using(guid) where run_id=? and b.name like '%lm' and subsystem='Combat' order by t",(run,))]
sv=collections.defaultdict(list); ar=[]; dr=collections.Counter(); direct=0; dirp=0
for t,n,ty,f,p in R:
    if ty!='taken': continue
    ab=dict((int(x.split(':')[0]),float(x.split(':')[1])) for x in p.get('absorbs','').split(',') if x)
    if 157128 in ab: sv[n].append((t,ab[157128],round(p['hp']/p['max_hp'],2)))
    if n.startswith('Braev') and p['kind']!='melee': direct+=1
    if 1277443 in ab: ar.append((p['spell'],p['kind'],p['original'],p['damage']+p['absorbed'],ab[1277443],round(ab[1277443]/(p['damage']+p['absorbed']),3)))
    if '432496' in p.get('taken_auras','') or '432502' in p.get('taken_auras',''): dr[n,[a for a in p.get('taken_auras','').split(',') if a.startswith(('432496','432502'))][0]]+=1
    for a in p.get('taken_auras','').split(','):
        if a.startswith(('53563','1244893','156910','465:')): dr[n,a]+=1
for k,v in sv.items(): print('Saved by the Light absorbed on',k,len(v),v[:5])
print('Armory of Light',len(ar),'of',direct,ar[:6]); print('taken auras',dr.most_common(12))
print('beacon heal ticks',sum(1 for r in R if r[2]=='done' and r[3]=='heal' and r[4]['spell'] in(53563,1244893)),'Beacon transfers',sum(1 for r in R if r[2]=='done' and r[3]=='heal' and r[4]['spell']==53652))
for who in('Braevlm','Kedrellm'):
    c=collections.Counter((nm.get(p['spell']),'enemy' if p.get('target_entry') else 'friend') for t,n,ty,f,p in R if n==who and ty in('cast_verified','cast_unverified'))
    secs=len({t//1000 for t,n,ty,f,p in R if n.startswith('Kedrel') and f=='damage'}); print(who,'combat s',secs,c.most_common(14))
print('heal cast fields',[ {k:p[k] for k in p if k.startswith('own_')} for t,n,ty,f,p in R if f=='heal' and ty=='cast' and 'own_shield_pct' in p and p.get('target','').startswith('Kedrel') and (p['own_shield_pct'] or p['own_heal_pct'])][:4])
print('SHIELD')
for t,n,ty,f,p in R:
    if f=='heal' and ty=='cast' and p.get('own_shield_pct',0)>60 and p.get('target','').startswith('Kedrel'): print(t,p['own_shield_pct'],p['now_pct'])
for t,n,ty,f,p in R:
    if ty=='taken' and n.startswith('Kedrel') and p.get('own_absorbed',0)>200000: print(t,p['own_absorbed'],p['absorbs'][:160],p['hp'],p['max_hp'])
