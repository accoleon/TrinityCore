import sys,sqlite3,json; sys.path.insert(0,'/tmp/nw/r')
from st import *
db=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro',uri=True)
s='Shaman-Elemental'
GCDS={188443,51505,470057,462620,117014,188196,191634,192058,198103}
R=C.defaultdict(lambda:[0,0.,0.]);W=C.Counter();ex=C.defaultdict(list);between=C.Counter();samples=[]
for k,X in D['ours'].items():
    g=X[s]['g']; t0=db.execute("select min(t) from event where run_id=3 and guid=? and subsystem='Combat' and feature='damage' and type='done' and json_extract(payload,'$.target_entry')>0 and t>=(select min(t) from event where run_id=3 and guid=? and type='keystone')",(g,g)).fetchone()[0]
    base=t0-X[s]['d'][0][0]*1000
    ev=[(t,ty,json.loads(p)) for t,ty,p in db.execute("select t,feature||'.'||type,payload from event where run_id=3 and guid=? and subsystem in('Combat','Movement') and feature not in('damage') order by t",(g,))]
    st={};hold=[]
    for t,ty,d in ev:
        if ty in('rotation.cast_verified','rotation.cast_unverified'):
            x=d.get('spell')
            if x not in GCDS or d.get('why') in('cancelled_by_core',) or 'refus' in str(d.get('why')): continue
            st.setdefault((x,round((t-(d.get('read_ms') or 0))/150)),t-(d.get('read_ms') or 0))
        elif ty=='rotation.cast' and d.get('what')=='face_hold': hold.append((t,d['spell'],d['cast_ms']))
        elif ty=='rotation.cast' and d.get('what')=='face_hold_end' and d['outcome']!='landed' and hold: hold[-1]=(hold[-1][0],hold[-1][1],0,t)
    S0=sorted((t,x) for (x,_),t in st.items())
    H={(h[1],h[0]):h for h in hold}
    ser=[]
    for t,x in S0:
        if ser and ser[-1][1]==x and t-ser[-1][0]<350: continue
        cm=0
        for h in hold:
            if h[1]==x and abs(h[0]-t)<200: cm=h[2]
        ser.append((t,x,cm))
    # cancelled casts occupy as well
    for h in hold:
        if len(h)>3: ser.append((h[0],-h[1],h[3]-h[0]))
    ser.sort()
    I=[]
    for a,b in zip(ser,ser[1:]):
        e=a[0]+max(950 if a[1]>0 else 0,a[2]); e=min(e,b[0]) 
        I.append((a[0],e,b[0],a[1],b[1]))
    ws=wins(X[s],5,30,L,0)
    for N_,w0,kk,h,v,cs in ws:
        b='5-7' if N_<8 else '8-13' if N_<14 else '14+'
        r=R[(h,b)];r[0]+=1; A=base+w0*1000;B=A+5000
        for x0,e,y0,x,y in I:
            q=min(y0,B)-max(e,A)
            if q>0: r[1]+=q
            if q>0 and x<0: r[2]+=q
            if q>400 and N_>=8:
                ex[(x,y)].append(q); samples.append((q,k,x0,e,y0,x,y,g))
for q in sorted(R): r=R[q];print(q,r[0],'idle %% %.1f'%(r[1]/r[0]/50),'after cancel %.1f'%(r[2]/r[0]/50))
n=sum(R[q][0] for q in R if q[1]!='5-7')
for a,v in sorted(ex.items(),key=lambda x:-sum(x[1]))[:16]: print((N.get(abs(a[0])),a[0]<0,N.get(abs(a[1]))),len(v),'share of time %.2f%%'%(sum(v)/n/50))
json.dump(samples,open('/tmp/nw/elesamples.json','w'))
# what is logged in the idle spans
Y=C.Counter()
for q,k,x0,e,y0,x,y,g in samples:
    ks=set()
    for f,p in db.execute("select subsystem||'.'||feature||'.'||type,payload from event where run_id=3 and guid=? and t between ? and ? and feature not in('damage','heal')",(g,x0,y0)):
        d=json.loads(p); ks.add(f+':'+str(d.get('what',''))+':'+str(d.get('gate','') or d.get('why','') or d.get('reason','')))
    for z in ks: Y[z]+=q
for a,b in Y.most_common(45): print('%.2f%%'%(b/n/50),a)
