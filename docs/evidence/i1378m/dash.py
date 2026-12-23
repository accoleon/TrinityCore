import sqlite3,json,sys,collections,math
c=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
dash=collections.Counter(); why=collections.Counter(); chase=0; melee=collections.defaultdict(list)
for g,n in c.execute("select guid,name from bot where name glob ?",(sys.argv[2],)).fetchall():
    ev=[(t,f+'.'+k,x or 0,y or 0,json.loads(j)) for t,f,k,x,y,j in c.execute("select t,feature,type,x,y,payload from event where guid=? order by id",(g,))]
    for i,(t,k,x,y,j) in enumerate(ev):
        if k=='encounter.move_ability' and j.get('why')!='hazard_escape': why[(j.get('why'),j.get('name'),j.get('result'))]+=1
        if k=='avoid.hazard' and j.get('what')=='ground' and j.get('source')=='Gravity Well':
            d=[(a[4].get('name'),a[4]['result'],a[0]-t) for a in ev if a[1]=='encounter.move_ability' and t-20<=a[0]<t+1000]
            tk=sum(1 for a in ev if a[1]=='damage.taken' and a[4].get('spell')==1255854 and t-50<=a[0]<t+2500)
            w=[a[4].get('unused_why') for a in ev if a[1]=='encounter.walk' and t<a[0]<t+3500][:1]
            dash[(str(d and (d[0][0],d[0][1],d[0][2]//100)),tk,'' if d else str(w)[:110])]+=1
            wh=[a for a in ev if a[1]=='damage.white' and t<a[0]<t+13000]
            if wh: melee['first white after ms'].append(wh[0][0]-t)
    wh=[a[0] for a in ev if a[1]=='damage.white']
    if wh:
        gaps=[b-a for a,b in zip(wh,wh[1:]) if 2500<b-a<20000]; melee['gap_s_per_bot'].append(sum(gaps)/1000)
for k,v in dash.most_common(30): print(v,k)
print(why.most_common(10))
for k,v in melee.items(): print(k,'median',sorted(v)[len(v)//2],'mean',round(sum(v)/len(v),1))
