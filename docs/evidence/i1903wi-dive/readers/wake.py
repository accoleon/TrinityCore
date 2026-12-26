"""wake.py FILE.sqlite...: what woke the second gather's Spirit of Hunger 11000620's pack: how, by whom, yards; the tank's and members' casts, damage and auras within 1.2 s before, the tank's yards to the stand."""
from hunger import *
def one(db,K):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True);S=K['start']
    E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
    if not E: return
    e=E[0];tk=next(g for g in K['members'] if K['members'][g][2]=='tank');st=(0,4123.9,-5112.9)
    r=c.execute("select b.begin_ms,b.unit,w.how,w.enemy,w.enemy_yd,w.notice_yd,b.begin_x,b.begin_y,w.caller from creature_combat b left join creature_woken w on w.combat=b.id where b.run_id=? and b.instance_id=? and b.begin_ms between ? and ? order by b.begin_ms",(K['run'],K['instance'],S+(e[0]-9)*1000,S+e[0]*1000)).fetchall()
    out=[];first=None
    for b,u,how,en,yd,ny,x,y,cl in r:
        n=K['unit'].get(u,(0,'?'))
        if n[0] not in(245855,241814,241813): continue
        t=(b-S)/1000;first=first or t
        out.append(f"{n[1].split()[-1]}@{t-e[0]:.1f} {how} {K['unit'].get(en,(0,'?'))[1][:7]} {yd or 0:.0f}yd")
    if not first: return
    p=near(K,tk,first)
    print(f"== {K['label']} lived {e[2]-e[0]:.0f} tank {((p[1]-st[1])**2+(p[2]-st[2])**2)**.5:.0f} yd from the stand | "+'; '.join(out))
    a=[]
    for t,g,ft,ty,d in K['ev']:
        if first-2.6<=t<=first+.25 and g in K['members'] and ft in('rotation','cooldown','pull','item') and ty in('cast_verified','cast_unverified','cast','chain','trinket','external_cast') and d.get('result') not in('target','member_wait'): a.append(f"{t-first:.1f} {str(SP.get(K['members'][g][1]))[:4]} {ty} {d.get('spell') or ''} {d.get('result') or d.get('what') or ''} {d.get('target') or ''}")
    d=[x for x in K['dealt'] if first-.1<=x[0]<=first+.6 and x[3] in(245855,241814,241813)]
    print('     ',' | '.join(a)[:700]);print('      first damage:',[(round(x[0]-first,2),SP.get(K['members'][x[1]][1]),K['unit'].get(x[2],(0,'?'))[1].split()[-1],x[4]) for x in d[:5]])
for f in sys.argv[1:]:
    for K in keys(f): one(f,K)
