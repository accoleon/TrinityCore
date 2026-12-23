"""windows.py PICKLES...: trash windows of 5 s by the creatures a dealer struck in them (1-2, 3-4, 5-7, 8+), and by those alive in the fight then: the log and every key."""
import sys, json, collections as C, statistics as S
import mj, ref
BOSS={241812,244100,246404}; bk=lambda n:0 if n<3 else 1 if n<5 else 2 if n<8 else 3
def share(rows):   # (t, who, entry, unit)
    W=C.defaultdict(set); boss=set(); life={}
    for t,w,e,u in rows:
        k=int(t//5)
        if e in BOSS: boss.add(k); continue
        a=life.setdefault(u,[t,t]); a[1]=t
        W[w,k].add(u)
    alive=C.Counter(k for a,b in life.values() for k in range(int(a//5),int(b//5)+1))
    dealt=C.defaultdict(lambda:[0]*4); fought=[0]*4
    for (w,k),v in W.items():
        if k not in boss: dealt[w][bk(len(v))]+=1
    for k,n in alive.items():
        if k not in boss: fought[bk(n)]+=1
    f=lambda v:' '.join('%3.0f'%(100*x/max(1,sum(v))) for x in v)
    return dealt,fought,f,sum(n for k,n in alive.items() if k not in boss)/max(1,sum(1 for k in alive if k not in boss))
def show(n,rows):
    d,a,f,m=share(rows); med=[S.median(100*v[i]/sum(v) for v in d.values()) for i in range(4)]
    print(f"{n:10} struck by a dealer (median of {len(d)}) "+' '.join('%3.0f'%x for x in med)+f" | alive in the fight {f(a)} mean {m:.1f}, {sum(a)*5} s"); return med[3]
if __name__=='__main__':
    R=json.load(open('ref.json')); D={'Arms','Elemental','Subtlety','Outlaw','Feral','ArmsOld'}
    print('share of the trash windows, percent: 1-2, 3-4, 5-7, 8 and more creatures')
    show('log',[(x[0],x[1],x[2],x[3]) for x in R['done'] if x[1] in D and x[2]])
    for d in sys.argv[1:]:
        for P in mj.load(d):
            rows=[(e[0],P['mem'][e[1]],e[4]['target_entry'],e[4]['target_guid']) for e in P['ev'] if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry') and e[1] in P['mem'] and mj.role(P['mem'][e[1]])=='dealer' and e[0]<2500]
            show(f"{d[-2:]} {P['s']} +{P['lv']}",rows)
