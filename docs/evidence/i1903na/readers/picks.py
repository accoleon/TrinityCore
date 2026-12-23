"""picks.py PK_DIR [SPEED]: the gathering spawn the puller takes at every distinct `Group.gate.pick` with trips: the quickest trip, and the
trip of the lowest health cost among those within 15 s of the quickest (costs of the straight approach, from the same row)."""
import pickle,sys
d=sys.argv[1]; speed=float(sys.argv[2]) if len(sys.argv)>2 else 8.05
print('key at_s old(sec,cost) new(sec,cost)')
n=0
for s in 'aa ab ac ba bb bc ca cb'.split():
    P=pickle.load(open(f'{d}/{s}.pkl','rb')); last=None
    for e in P['ev']:
        if (e[2],e[3])!=('gate','pick') or not e[4].get('trips'): continue
        cost={c.split(':')[0]:int(c.split(':')[1]) for c in e[4]['costs'].split()}
        t=[(k,int(y)/speed+int(f),cost.get(k,0)) for k,y,f in (x.split(':') for x in e[4]['trips'].split())]
        old=min(t,key=lambda x:x[1]); new=min((x for x in t if x[1]<=old[1]+15),key=lambda x:(x[2],x[1])); n+=1
        if (old[0],new[0])!=last and old[0]!=new[0]: print(s,round(e[0]),*(f'{k} {a:.0f}s {c}%' for k,a,c in (old,new)))
        last=(old[0],new[0])
print('picks',n)
