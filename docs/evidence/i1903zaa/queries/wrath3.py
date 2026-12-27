import sqlite3,statistics as S,sys
o=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
Y={}
for i,t,x,y in o.execute("select c.instance_id,c.end_ms,c.end_x,c.end_y from creature_combat c join unit u on u.id=c.unit where u.entry=241809 and c.end_hp=0"): Y.setdefault(i,[]).append((t,x,y))
M={}
for i,u,b,e,bx,by,ex,ey in o.execute("select c.instance_id,c.unit,c.begin_ms,c.end_ms,c.begin_x,c.begin_y,c.end_x,c.end_y from creature_combat c join unit u on u.id=c.unit where u.entry=241808"): M.setdefault(u,[]).append((i,b,e,bx,by,ex,ey))
h={}
for s,t,a,r,i in o.execute("select d.source,d.t,d.original,d.armor,d.instance_id from damage_taken d join unit u on u.id=d.source where u.entry=241808 and coalesce(d.spell,0)=0 and d.outcome='normal' and d.original>0"):
    m=[x for x in M.get(s,[]) if x[1]<=t<=x[2]+200 and (i is None or i==x[0])]
    if not m: continue
    n=len([1 for (yt,yx,yy) in Y.get(m[0][0],[]) if t-60000<yt<t and yt>=m[0][1]-60000 and (yx-m[0][5])**2+(yy-m[0][6])**2<2500])
    h.setdefault(n,[]).append(a*(1+(r or 0)/3080))
for n in sorted(h): print(n,len(h[n]),'p10/50/90',[round(sorted(h[n])[int(p*(len(h[n])-1))]/1e6,2) for p in (.1,.5,.9)])
print('per matriarch: deaths of cubs (s, yd), hits (s: size M)')
H={}
for s,t,a,r,i in o.execute("select d.source,d.t,d.original,d.armor,d.instance_id from damage_taken d join unit u on u.id=d.source where u.entry=241808 and coalesce(d.spell,0)=0 and d.outcome='normal' and d.original>0 order by d.t"): H.setdefault(s,[]).append((t,a*(1+(r or 0)/3080)/1.38e6,i))
k=0
for s in M:
    for (i,b,e,bx,by,ex,ey) in M[s]:
        hs=[(round((t-b)/1000,1),round(x,1)) for t,x,j in H.get(s,[]) if b<=t<=e and (j is None or j==i)]
        ys=sorted((round((t-b)/1000,1),round(((x-ex)**2+(y-ey)**2)**.5)) for t,x,y in Y.get(i,[]) if b-60000<t<e)
        if len(ys)>=4 and len(hs)>6 and i in (1,2,3):
            print(i,s,round((e-b)/1000),ys,hs[:26]); k+=1
