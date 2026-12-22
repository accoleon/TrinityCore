exec(open('fac.py').read().split("def s(z)")[0].replace("print(p,","(lambda *a:0)(p,"))
RM=99e4; tr=sum(v for k,z in R20.items() if k!=23920 for q,v in z)
O=sum(v for z in O20.values() for q,v in z)/7; m=lambda z:st.mean(v for q,v in z)
num=siz=0; rows=[]
for k in set(R20)|set(O20):
    if k==23920: continue
    a,b=R20.get(k,[]),O20.get(k,[]); na,nb=len(a),len(b)/7
    ma=m(a) if a else m(b); mb=m(b) if b else ma
    # crit share evened: the size of a hit at our crit share with the log's plain and critical sizes over the whole fight
    c=(na-nb)*ma; z=nb*(ma-mb); num+=c; siz+=z; rows.append((c+z,k,c,z,na,nb))
print(f'on her without the reflected bolt: log {tr/1e6:.2f} M, ours {O/1e6:.2f} M; by number of hits {num/1e6:.2f}, by size of a hit {siz/1e6:.2f}')
for t,k,c,z,na,nb in sorted(rows,reverse=True)[:12]: print(f"  {NM.get(k,k)}: {t/1e6:+.2f} M (hits {c/1e6:+.2f}, {na} against {nb:.1f}; size {z/1e6:+.2f})")
# crit share over the first 20 s, all direct hits
f=lambda D:sum(q for k in(12294,50622,260798,1269383,7384,446005,445579) for q,v in D.get(k,[]))/sum(len(D.get(k,[])) for k in(12294,50622,260798,1269383,7384,446005,445579))
print('critical share of the strikes: log',round(f(R20),2),'ours',round(f(O20),2))
