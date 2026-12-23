import pickle,sys,collections as C
L=pickle.load(open('/tmp/qt/w/lite.pkl','rb')); GAP=float(sys.argv[2]) if len(sys.argv)>2 else 12
for k in sys.argv[1].split(','):
    s=L[k]; B={241812,244100,246404}
    sm={253035,253058,248685,250478}
    # summons/stragglers: keep every creature that dies
    c=sorted((a,b,s['ent'][g],g) for g,(a,b) in s['life'].items() if g in s['kill'] or s['ent'][g] in B)
    print('==',k,s['boss']); cl=[]
    for x in c:
        if cl and x[2] not in B and cl[-1][0][2] not in B and x[0]-cl[-1][-1][0]<=GAP: cl[-1].append(x)
        else: cl.append([x])
    for i,q in enumerate(cl):
        a=q[0][0]; z=q[-1][0]; e=max(x[1] for x in q); nxt=cl[i+1][0][0] if i+1<len(cl) else None
        N=int(nxt) if nxt else int(e)
        ooc=sum(not s['fight'][j] for j in range(int(a),min(N,s['n'])))
        al=[s['alive'].get(j,0) for j in range(int(a),min(N,s['n']))]
        ks=sorted(x[1] for x in q)
        print(f"{a:6.0f} contacts {z-a:3.0f}s new {len(q):2} beside {s['alive'].get(int(a)-1,0):2} len {e-a:4.0f} next+{(nxt or e)-a:4.0f} ooc {ooc:3} meanalive {sum(al)/max(1,len(al)):4.1f} | "+' '.join(f'{n}x{v}' for n,v in C.Counter(x[2] for x in q).most_common(7)))
