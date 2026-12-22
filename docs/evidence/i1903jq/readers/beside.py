"""beside.py RUN - of the low seconds in which the search ended at the pull being fought: is another route pull within 80 yd whose creatures still wait (by where and when they were drawn later)"""
import sys,json; from lib import *
P=load(sys.argv[1]); route=json.load(open(W+'route.json')) if len(sys.argv)>2 else None
# spawn -> route pull and where it stood when drawn, over all parties
pull={}; at={}
for p in P.values():
    for t,_,k,d in p['rows']:
        if k=='pull.engaged' and d.get('spawn_id'): at.setdefault(d['spawn_id'],[]).append((d['x'],d['y']))
at={s:(st.median(x for x,_ in v),st.median(y for _,y in v)) for s,v in at.items()}
import re
for lv in(20,24):
    K=C.Counter(); n=0
    for p in P.values():
        if p['level']!=lv: continue
        n+=1; G=grid(p); eng={d['spawn_id']:t for t,_,k,d in p['rows'] if k=='pull.engaged' and d.get('spawn_id')}; ev=[(t,d) for t,_,k,d in p['rows'] if k=='pull.leftover']; i=0; w=''
        pos=p['pos']['Brewmaster']; pt=[x[0] for x in pos]
        for x in G['act']:
            while i<len(ev) and ev[i][0]<=x+1: w=ev[i][1]['result']+' '+ev[i][1].get('why',''); i+=1
            if not(0<len(G['A'][x])<=3 and re.fullmatch(r'refused (\d+:none_waits|pack_not_fighting.*)',w)): continue
            q=pos[max(0,bisect.bisect_right(pt,x)-1)]
            nx=sorted((t,s) for s,t in eng.items() if t>x+3)[:1]
            c='none after'
            if nx: d=math.dist(at[nx[0][1]],q[1:3]); c='next drawn within 40 yd' if d<=40 else '40-80 yd' if d<=80 else '80-120 yd' if d<=120 else '120-160 yd' if d<=160 else 'over 160 yd'
            K[w.split()[1][-10:],c]+=1
    print(f'+{lv} s a party',{k:round(v/n) for k,v in K.most_common()})
