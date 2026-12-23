"""dummy.py DB START_MS NAME: the staged paladin: casts, seconds between two Judgments by the Holy Shocks between them, and what its Avenging Wraths gave"""
import sys,sqlite3,json,collections as C,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); g=c.execute("select guid from bot where name=? order by guid desc",(sys.argv[3],)).fetchone()[0]
ev=[(t,f,y,json.loads(p)) for t,f,y,p in c.execute("select t,feature,type,payload from event where guid=? and t>=? order by t",(g,int(sys.argv[2])))]
cs=sorted(((t-(d.get('read_ms') or 0))/1000,d['spell']) for t,f,y,d in ev if f=='rotation' and y in('cast_verified','cast_unverified'))
print('casts',C.Counter(s for _,s in cs).most_common(),'in',round(cs[-1][0]-cs[0][0]),'s')
j=[t for t,s in cs if s in(275773,1241413)];h=[t for t,s in cs if s==20473];T=C.defaultdict(list)
for a,b in zip(j,j[1:]): T[sum(a<=t<=b for t in h)].append(round(b-a,1))
for k in sorted(T): print('Holy Shocks between',k,sorted(T[k]))
print('aura rows',C.Counter((d.get('what'),d.get('spell')) for t,f,y,d in ev if f=='metrics' and y=='aura' and d.get('spell') in(432496,432502,54149,31884)))
aw=[t for t,s in cs if s==31884]
w=[(t/1000,d['spell']) for t,f,y,d in ev if y=='done' and d.get('spell') in(432616,441590)]
for a in aw: print('Avenging Wrath at',round(a-cs[0][0],1),'Sacred Weapon strikes in the 20 s before, after',sum(a-20<t<a for t,_ in w),sum(a<t<a+20 for t,_ in w),'armament casts near',[(round(t-a,1),s) for t,s in cs if s in(432459,432472) and abs(t-a)<25])
