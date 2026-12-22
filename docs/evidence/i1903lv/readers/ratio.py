"""ratio.py: the log's hits as unmitigated (non-critical, before the target's modifiers) damage by the druid's own buffs."""
import sqlite3,json,collections as C,statistics as st
r=sqlite3.connect('/home/accoleon/wowmidnight-runtime/tmp-lv/ref.sqlite')
K={102558:'Inc',204066:'Beam',1308647:'Spirit',1301286:'Claws',2825:'Lust',192081:'IF'}
# intervals of the druid's buffs, as the event's own list leaves some out
I=C.defaultdict(list); on={}
for t,ty,ab in r.execute("select t,type,ab from ev where side='target:Buffs' order by rowid"):
    if ab in K:
        if ty=='applybuff': on[ab]=t
        elif ty=='removebuff': I[ab].append((on.pop(ab,0),t))
f=lambda ab,t:any(a<=t<=b for a,b in I[ab])
for ab,name in((77758,'Thrash'),(164812,'Moonfire'),(192090,'Bleed'),(414613,'Beam'),(33917,'Mangle'),(1308093,'Wrath'),(1301157,'Thorn'),(1,'swing')):
    G=C.defaultdict(list)
    for t,js in r.execute("select t,js from ev where side='source:DamageDone' and ab=?",(ab,)):
        j=json.loads(js); u=j.get('unmitigatedAmount')
        if not u: continue
        c=2 if j['hitType']==2 else 1
        G[(('tick',) if j.get('tick') else ())+tuple(v for k,v in K.items() if f(k,t))].append((u,(j['amount']+j.get('absorbed',0))/u,j['hitType']))
    for k,v in sorted(G.items(),key=lambda x:-len(x[1]))[:5]:
        print(name,k,len(v),'unmitigated median %.0f'%st.median(x[0] for x in v),'taken: normal %.2f'%st.median([x[1] for x in v if x[2]==1] or [0]),'crit %.2f'%st.median([x[1] for x in v if x[2]==2] or [0]))
