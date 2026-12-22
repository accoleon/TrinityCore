"""spirit.py: per party the first Spirit of Hunger 245855 that died: first contact, stand of its gather, dead, party damage on it a second and its share of all, creatures struck beside it, from what fight"""
from lib import *
for r,R in(('r4',3),('r5',2)):
    agg=C.defaultdict(list)
    for p in parties('../%s.sqlite'%r,R):
        F={};dead={}
        alld=[];st_=[]
        for t,g,k,pl,x,y in p['ev']:
            if t>330:break
            if k=='pull.chain' and '"result":"stand"' in pl: st_.append(t)
            if k in('damage.done','damage.taken') and '245855' in pl:
                d=J(pl);u=d.get('target_guid') if k=='damage.done' else d['source_guid']
                if (d.get('target_entry') if k=='damage.done' else d['source_entry'])!=245855: continue
                F.setdefault(u,[t,0,None,C.Counter(),None])
                if k=='damage.done':
                    F[u][1]+=d['amount'];F[u][3][p['M'][g]]+=d['amount']
                    if F[u][4] is None:F[u][4]=t
                    if d['killed']:F[u][2]=t
            if k=='damage.done' and '"target_entry":0,' not in pl:
                d=J(pl);alld.append((t,d['amount'],d['target_guid']))
        D=[(v[2],u) for u,v in F.items() if v[2]]
        if not D:print(r,p['s'],'none');continue
        t1,u=min(D);v=F[u]
        a=v[4];tot=sum(x for t,x,_ in alld if a<=t<=t1);n=len({z for t,x,z in alld if a<=t<=t1})
        prev=[x for x in st_ if x<=t1]
        print(r,p['s'],'+%d'%p['lv'],'spirits met %d'%len(F),'contact %.0f struck %.0f dead %.0f'%(v[0],a,t1),'on it %.2f M/s of %.2f (%.0f%%)'%(v[1]/1e6/(t1-a),tot/1e6/(t1-a),100*v[1]/tot),'creatures struck meanwhile',n,'stands',[round(x) for i,x in enumerate(prev) if i==0 or x-prev[i-1]>5],{k:'%.0f%%'%(100*w/v[1]) for k,w in v[3].most_common()})
        agg[p['lv']].append((v[0],t1-v[0],100*v[1]/tot,tot/1e6/(t1-a)))
    for lv,x in agg.items():print(r,lv,'median contact %.0f, contact to death %.0f, share %.0f%%, all M/s %.2f'%tuple(st.median(z[i] for z in x) for i in range(4)))
