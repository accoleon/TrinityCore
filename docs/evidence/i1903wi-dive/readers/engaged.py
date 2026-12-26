"""engaged.py FILE.sqlite...: seconds from an effigy's summon until it is in combat with a member, until the first focus order on it, its distance to the tank then, its life; first effigy of the second gather."""
from hunger import *
for p in sys.argv[1:]:
    c=sqlite3.connect(p)
    for K in keys(p):
        E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
        if not E: continue
        e=E[0]
        u={x for x,(en,*_) in K['unit'].items() if en==245567}
        rows=[r for r in c.execute("select unit,begin_ms,reason from creature_combat where run_id=? and begin_ms between ? and ? order by begin_ms",(K['run'],K['start']+int(e[0]*1000)-1500,K['start']+int((e[2]+1)*1000))) if r[0] in u][:1]
        J=[(t,f,ty,d) for t,g,f,ty,d in K['ev'] if t>=e[0]-3]
        o=next((t for t,f,ty,d in J if f=='controller' and ty=='order' and d.get('target_entry')==245567 and d.get('kind')=='target' and d.get('state')=='issued'),None)
        col=next((t for t,f,ty,d in J if ty=='chain' and d.get('result')=='collapsed'),None)
        sf=[(round(t-e[0],1),d.get('entry') or (d.get('at_stand'),d.get('summoners'),d.get('kill_first_near'),d.get('kill_first_away'))) for t,f,ty,d in J if f=='controller' and ty in('stand_focus','priority_enemy','priority')][:9]
        r=lambda x:x is not None and round(x-e[0],1)
        print(p[:3],K['label'].split()[1],'life',r(e[2]),'combat after',rows and (r((rows[0][1]-K['start'])/1000),rows[0][2]),'first order',r(o),'collapsed',r(col),sf)
