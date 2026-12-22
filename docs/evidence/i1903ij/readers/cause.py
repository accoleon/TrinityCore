# cause.py CLASSES OUTCOMES FILES... : for each keystone carry, every carried creature that struck a member other than the tank during the carry: the
# first member struck, the tank's damage on that creature before, that member's own damage on it, the member's yards from the tank, the healing done before
import sqlite3,sys,json,collections as C,math,statistics as st
cl=json.load(open(sys.argv[1])); want=set(sys.argv[2].split('|')); SP={'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
car={241808,241809,241813,241814,245855,245567,241816}
key=('i1903ea','i1903gf','i1903gv','i1903gz','i1903hm','i1903hv','i1903hw','i1903ie','i1903ij')
T=C.Counter(); V=C.Counter(); yd=[]; walk=[]; rows=0
for f in sys.argv[3:]:
    c=sqlite3.connect(f); fn=f.split('/')[-1].split('_')[0]
    if fn[:7] not in key: continue
    nm=None
    for w,t0,tank,ar in c.execute("select id,t,tank,arch from win").fetchall():
        o=next((o for o in cl if o['f']==fn and o['w']==w),None)
        if not o or o['oc'] not in want: continue
        nm={g:SP.get(n[:4],'?') for g,n in c.execute("select guid,name from nm where arch=?",(ar,))}
        stop=min(v for v in (o['E'] if o['E'] else 999,o['end'] or 999,o['wipe'] or 999,149)); lo=o['first'] or 0
        dm=C.defaultdict(C.Counter); pos={}; heal=0; first={}
        own={g for g,n in c.execute("select guid,name from nm where arch=?",(ar,)) if n[-2:]==o['p'] and abs(g-tank)<=5}
        for t,g,ft,ty,x,y,p in c.execute("select t,guid,feature,type,x,y,payload from ev where win=? and feature in('damage','heal') and type in('done','taken','white') and t>=? and t<=? order by t",(w,t0-3000,t0+stop*1000)):
            if g not in own: continue
            if x: pos[g]=(x,y)
            d=json.loads(p)
            if ft=='heal' and nm.get(g)=='Resto': heal+=d.get('effective',0)
            elif ft=='damage' and ty in('done','white'): dm[d.get('target_guid')][g]+=d.get('amount') or d.get('damage') or 0
            elif ft=='damage' and ty=='taken' and g!=tank and d.get('source_entry') in car and d.get('kind')=='melee' and (t-t0)/1000>=lo-1:
                u=d['source_guid']
                if u not in first:
                    first[u]=1; r=(t-t0)/1000; q=math.dist(pos[g],pos[tank]) if tank in pos and g in pos else -1
                    k=('tank has not struck it' if not dm[u][tank] else 'tank struck it')+', '+('the member has not either' if not dm[u][g] else 'the member has')
                    T[k]+=1; V[nm[g]]+=1; yd.append(q); rows+=1; walk.append('walk' if o['rg'] is not None and r>=o['rg'] else 'draw')
                    print(f"{fn} {w} {o['p']} +{o['lv']} {o['oc']} {r:5.1f}s {d['source'][:20]:20} on {nm[g]:6} {q:4.0f} yd from tank; tank dmg {dm[u][tank]//1000}k member dmg {dm[u][g]//1000}k healed {heal//1000}k")
print(rows,'creatures;',dict(T)); print('struck',dict(V),'median yd from tank',round(st.median(yd)) if yd else None,'over 20 yd',sum(q>20 for q in yd),dict(C.Counter(walk)))
