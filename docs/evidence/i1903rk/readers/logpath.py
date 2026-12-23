"""logpath.py SIDES.pkl key a b step: tank and party mean place, creatures in the fight with entry, the party's damage in the step (M); T from the Sentinel's end."""
import sys; sys.path.insert(0,'/tmp/rk'); import slib, collections as C, bisect
S=slib.load(sys.argv[1])
for k in sys.argv[2].split(','):
    s=S[k]; o={b[0]:b for b in s.s['boss']}[244100][2]; a,b,st=map(int,sys.argv[3:6]); P=dict(s.s['pos']); d=C.Counter()
    for x in s.s['d']: d[int((x[0]-o)//st)]+=x[3]
    print('==',k)
    for i in range(a,b,st):
        r=[]
        for q in ('Blood','Holy','Arms','Elemental','Subtlety'):
            p=P[q]; j=bisect.bisect_left([z[0] for z in p],o+i); z=p[min(j,len(p)-1)]; r.append('%s %5.0f %6.0f'%(q[:2],z[1],z[2]) if abs(z[0]-o-i)<6 else q[:2]+' -          ')
        al=C.Counter(s.ent[g] for g in s.alive.get(int(o+i),()))
        print('%4d %s | %5.1f M/s | %s'%(i,' | '.join(r),d[i//st]/st/1e6,' '.join('%d%s'%(e,'x%d'%n if n>1 else '') for e,n in al.items())))
