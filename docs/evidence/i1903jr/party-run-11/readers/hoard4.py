import sys,sqlite3,json,collections as C
c=sqlite3.connect('file:../unpacked/run11.sqlite?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
for name,enc_death in (('Kukokarnwa',211),('Tuflashorwb',118),('Kukokarnwc',175),('Kukokarnwd',198),('Tuflashorwa',216),('Tuflashorwc',194),('Kukokarnwb',300)):
    g=[g for g,x in n.items() if x==name][0]
    s=name[-2:]
    rows=c.execute("select opened_ms,ended_ms from encounter where run_id=2 and name='The Hoardmonger' and instance_id=(select json_extract(payload,'$.instance_id') from event where run_id=2 and guid=? and feature='run' and type='keystone' limit 1) order by opened_ms",(g,)).fetchall()
    a=rows[0][0]; t=a+enc_death*1000
    print('==',name,enc_death)
    for u,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=2 and guid=? and t between ? and ? and ((feature='damage' and type='taken') or (feature='encounter') or (feature='avoid') or (feature='heal' and type='done' and payload like ?) or (feature='rotation' and type='cast_verified')) order by t",(g,t-8000,t+500,'%"target":"'+name+'"%')):
        d=json.loads(p)
        if f=='damage': print('  %.1f taken %s %.0f%% hp %.0f%%'%((u-a)/1000,d['spell'],100*d['damage']/d['max_hp'],100*d.get('hp',0)/d['max_hp']))
        elif f=='rotation': print('  %.1f cast %s'%((u-a)/1000,d['spell']))
        elif f!='heal': print('  %.1f %s.%s %s'%((u-a)/1000,f,ty,str(d)[:140]))
