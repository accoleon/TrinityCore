"""Each Earthquake landing 1247366/1247367: share of health taken, health before; log FILE.pkl | wave DB (adapted from i1903rp-nanea/readers/volleys.py)."""
import pickle,sqlite3,sys,collections as C
if sys.argv[1]=='log':
    for f in sys.argv[2:]:
        d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; z=d['zero']
        nm=lambda i:(act.get(i,{}).get('icon') or act.get(i,{}).get('subType') or str(i))
        tot=[e for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1309931]
        t0=[];
        for e in tot:
            if not t0 or e['timestamp']-t0[-1]>14000: t0.append(e['timestamp'])
        out=[]
        for e in T['DamageTaken','Friendlies']:
            if e.get('abilityGameID') in(1247366,1247367) and e.get('maxHitPoints'):
                a=e.get('amount',0); ab=e.get('absorbed',0); m=e['maxHitPoints']; h=e.get('hitPoints',0)
                since=[(e['timestamp']-x)/1000 for x in t0 if x<=e['timestamp']]
                out.append('%d %s %s +%s dmg %d%% abs %d%% unmit %d%% hp %d->%d%%'%((e['timestamp']-z)/1000,nm(e['targetID']),'L' if e['abilityGameID']==1247366 else 'T','%.1f'%since[-1] if since else '-',100*a/m,100*ab/m,100*(e.get('unmitigatedAmount') or 0)/m,100*(h+a)/m,100*h/m))
        print(f); print('\n'.join('   '+x for x in out))
else:
    d=sqlite3.connect(f'file:{sys.argv[2]}?mode=ro',uri=True); keep=sys.argv[3] if len(sys.argv)>3 else None
    runs=d.execute('select instance_id,max(started_ms),route from keystone_run group by 1 order by 1').fetchall()
    for n,(i,s0,rt) in enumerate(runs):
        L=chr(97+n)
        if keep and L not in keep: continue
        fl=[t for t, in d.execute('select t from damage_taken where instance_id=? and spell=1309931 order by t',(i,))]; t0=[]
        for t in fl:
            if not t0 or t-t0[-1]>14000: t0.append(t)
        for t,g,sp,hr,ab,orig,m,h,ok in d.execute('select t,guid,spell,health_removed,absorbed,original,max_hp,hp,overkill from damage_taken where instance_id=? and spell in(1247366,1247367) order by t',(i,)):
            who=d.execute('select name,spec from keystone_member where guid=?',(g,)).fetchone()
            since=[(t-x)/1000 for x in t0 if x<=t]
            print(L,'%d'%((t-s0)/1000),who[0][:9],who[1],'L' if sp==1247366 else 'T','+%.1f'%since[-1] if since else '-','dmg %d%% abs %d%% orig %d%% hp %d->%d%% over %d%%'%(100*hr/m,100*ab/m,100*orig/m,100*(h+hr)/m,100*h/m,100*(ok or 0)/m))
