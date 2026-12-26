"""entries.py ARCHIVE: the entries of lastsecond.py told apart by the member's place as its walk was ordered: how far outside this circle it stood, and whether in another announced circle."""
import sys,sqlite3,json,math,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
nm=dict(c.execute('select guid,name from bot')); G=collections.defaultdict(list)
for t,g,i,p in c.execute("select t,guid,instance_id,payload from event_row where feature='avoid' and type='hazard' and payload like '%hazard_x%'"):
    p=json.loads(p); left=p.get('cast_left_ms') if p['what']=='ground' else p.get('lands_in_ms')
    if p.get('spell_id') in (1297701,1247030,1235795,1235635) and left and left>0: G[i].append((t,g,p['what'],p['hazard_x'],p['hazard_y'],p['radius']+1.5,left,p.get('hazard_yd'),p))
n=collections.Counter(); ex=[]
for i,L in G.items():
    circ={}
    for t,g,w,x,y,r,l,h,p in L: circ.setdefault((round(x,1),round(y,1),round((t+l)/1500)),(x,y,r,t+l,t))
    for t,g,w,x,y,r,l,h,p in L:
        if w!='ground' or l>1050 or 'spot_x' not in p: continue
        q=c.execute('select x/100.0,y/100.0 from member_sample where guid=? and t<=? order by t desc limit 1',(g,t)).fetchone()
        d0=h+1.5; sx,sy=p['spot_x'],p['spot_y']
        inside=d0<=r
        n['orders in the last second',p.get('spell'),'stands inside' if inside else 'stands outside']+=1
        if q and not inside:
            # nearest approach of the straight walk
            dx,dy=sx-q[0],sy-q[1]; L2=dx*dx+dy*dy or 1; u=max(0,min(1,((x-q[0])*dx+(y-q[1])*dy)/L2)); m=math.hypot(q[0]+u*dx-x,q[1]+u*dy-y)
            n['   of those outside: straight walk goes', 'into it' if m<r-.3 else 'clear of it']+=1
for k,v in sorted(n.items(),key=str): print(v,*k)
