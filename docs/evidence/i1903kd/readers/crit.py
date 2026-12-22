"""crit.py PKL..: Outlaw builders: crit over the median plain hit in the same 12 s, reference and ours, with the seconds since the last Unseen Blade/Killing Spree strike"""
import pickle,sys,statistics as st,collections as C
R=pickle.load(open('ref.pkl','rb')); UB={441144}; KS={57841,57842,51690}
def go(name,ev):
    out=C.Counter(); L=[]
    for s in(193315,197834,185763,315341,2098):
        h=[(t,a) for t,sp,a,c in ev if sp==s and not c]; k=[(t,a) for t,sp,a,c in ev if sp==s and c]
        q=[]
        for t,a in k:
            n=[x for u,x in h if abs(u-t)<12]
            if len(n)>=2:
                f=[t-u for u,sp,_,_ in ev if sp in UB|KS and 0<=t-u]
                q.append((a/st.median(n),min(f) if f else 99))
        if q: L.append(f"{s}: n{len(q)} median {st.median(x for x,_ in q):.2f} share>2.3 {sum(x>2.3 for x,_ in q)/len(q):.2f} fazed<10s {sum(f<10 for _,f in q)/len(q):.2f}")
    print(name,'|',' | '.join(L))
rv=[(t,e['abilityGameID'],e['amount']+e.get('absorbed',0),e.get('hitType')==2) for t,e in R['done'] if e['type']=='damage' and e.get('sourceID')==5 and 1301<t<1398]
print(C.Counter((s,R['ab'].get(s)) for t,s,a,c in rv).most_common(24)); go('ref',rv)
for w in('w2','w3','w4'):
    allq=[]
    for p,v in pickle.load(open(f'js/{w}.pkl','rb')).items():
        ev=[(r[0],r[4].get('spell',0),r[4]['amount'],bool(r[4].get('crit'))) for r in v['rows'] if r[1]=='Saed' and r[2]=='damage' and r[3]=='done' and r[4].get('target_entry')==244889]
        go(w+' '+p,ev)
