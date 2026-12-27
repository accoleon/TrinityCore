"""gift.py ARCHIVE...: at each Blessing of Sacrifice given: the healer's health, its own expected loss of 8 s, the member's, and the healer's lowest health in the 12 s after."""
import sys,sqlite3,json
R=[]
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    sp={g:s for g,s in c.execute('select guid,spec from keystone_member')}
    k={g:r for r,g in c.execute('select keystone_run,guid from keystone_member')}; hl={k[g]:g for g in sp if sp[g]==65}
    for t,g in c.execute('select t,guid from member_aura where spell=6940 and what=0').fetchall():
        H=hl.get(k.get(g))
        if g==H or not H: continue
        def fc(x):
            r=c.execute("select payload from event_row where guid=? and type='defensive_forecast' and t between ? and ? order by t desc limit 1",(x,t-3200,t)).fetchone(); return json.loads(r[0])['ahead_pct'] if r else 0
        s=[100*a/b for a,b in c.execute('select hp,max_hp from member_sample where guid=? and t between ? and ?',(H,t-400,t+12000)) if b]
        if s: R.append((s[0],fc(H),fc(g),min(s)))
print('gifts',len(R),'healer under 30 %:',sum(r[3]<30 for r in R))
for share in (.2,.3,.4):
    for lim in (0,10,25,40):
        ref=[r for r in R if r[0]-r[1]-share*r[2]<lim]; print(f'share {share} limit {lim}: refused {len(ref)}, of them the healer under 30 % {sum(r[3]<30 for r in ref)}, under 15 % {sum(r[3]<15 for r in ref)} of {sum(r[3]<15 for r in R)}')
