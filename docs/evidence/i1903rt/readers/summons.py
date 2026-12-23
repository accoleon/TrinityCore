"""summons.py: every Magma Totem and Starvation Effigy of the logs and of ours: life from its first blow taken or dealt to its death, the health it had (damage taken net of overkill), who struck it, blows on the party."""
import lib,collections as C,statistics as st
S=lib.load('S.pkl')
G={'log +24':['26968381'],'log +21':['22980036'],'ours +20':[k for k in S if k[:3]=='rga'],'ours +24':[k for k in S if k[:3]=='rgb']}
for e,nm in((248666,'Magma Totem'),(245567,'Starvation Effigy')):
    for g,ks in G.items():
        life=[];hp=[];sh=C.Counter();n=dead=0;hits=0;fd=[];alive=0
        for k in ks:
            s=S[k]; D=C.defaultdict(list); K=C.defaultdict(list)
            for x in s.s['d']:
                if x[6]==e: D[x[5]].append(x)
            for t,c,m in s.s['k']: K[c].append(t)
            ids=set(D)
            if e==248666: ids|={c for c in K if str(c).find('-248666-')>0}
            for c in ids:
                n+=1; ts=[x[0] for x in D[c]]+K[c]; a=min(ts); hits+=len(K[c])
                kill=[x[0] for x in D[c] if x[7]]
                if D[c]: fd.append(min(x[0] for x in D[c])-a)
                for x in D[c]: sh[x[1]]+=x[3]
                if kill: dead+=1; life.append(kill[0]-a); hp.append(sum(x[3] for x in D[c]))
        T=sum(sh.values()) or 1
        print(nm,g,'n',n,'killed',dead,'life median %.1f max %.1f'%(st.median(life),max(life)) if life else '','over 8 s',sum(x>8 for x in life),'health %.2fM'%(st.median(hp)/1e6) if hp else '','blows on the party a creature %.1f'%(hits/max(1,n)),'first strike after %.1f'%st.median(fd) if fd else '',{q:round(v/T,2) for q,v in sh.most_common()})
