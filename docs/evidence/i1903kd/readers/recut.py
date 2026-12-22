"""recut.py IN.pkl OUT.pkl: ends each Nanea fight at the last auto attack a living dealer or the tank landed on her: she is beaten at 1 health, no auto follows, bleeds and
damage over time go on. Prints the seconds, the damage of players and pets until then, and what each dealer did a second"""
import pickle,sys,statistics as st,collections as C
O=pickle.load(open(sys.argv[1],'rb')); A=C.defaultdict(list)
for p,v in O.items():
    w=[t for t,m,ft,ty,d,x,y in v['rows'] if ft=='damage' and d.get('target_entry')==244889 and (ty=='white' or ty=='done' and d.get('spell')==0) and t>=0]
    e=max(w); v['b']=v['a']+e; dn=0; r=C.Counter()
    for t,m,ft,ty,d,x,y in v['rows']:
        if ft=='damage' and ty in('done','pet_done') and d.get('amount') and 0<=t<=e+.2:
            if d.get('target_entry')==244889: dn+=d['amount']
            if d.get('target_entry'): r[m]+=d['amount']/e/1e3
    dead=sorted({m for t,m,ft,ty,d,x,y in v['rows'] if ty=='died' and 0<t<=e})
    print(p,f"{e:.0f} s, on her {dn/1e6:.1f} M;",{k:round(x) for k,x in r.items()},f"all {sum(r.values()):.0f}",'died: '+','.join(dead) if dead else '')
    if not dead:
        for k,x in r.items(): A[k].append(x)
        A['party'].append(sum(r.values()))
print('nobody dead:',{k:f"{st.mean(x):.0f} +- {st.stdev(x)/len(x)**.5:.0f}" for k,x in A.items()})
pickle.dump(O,open(sys.argv[2],'wb'))
