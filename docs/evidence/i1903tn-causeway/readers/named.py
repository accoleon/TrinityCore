"""named.py RAW_DIR LOG.pkl...: hostile casts each member names on the first Warbringer to die (A), the second (B) and the rest (o) in 6 s steps over the causeway, with both healths; and per key the share of the
casts named on either that went to A while both stand, by the health lead of B over A."""
import pickle,sys,collections as C,sqlite3
from pathlib import Path
from cw import pack,hpat
DEAL=('Arms','Subtlety','Elemental','Arcane','Demonology','Outlaw','Feral','Havoc','Devourer','Enhancement','Unholy','Frost','Fury','Fire','Assassination','BeastMastery','Balance','Devastation','Affliction','Destruction','Shadow','Marksmanship','Survival','Retribution','Windwalker','Augmentation')
def casts(d,f):
    if d['side']=='log':
        raw=pickle.load(open(f'{sys.argv[1]}/{d["name"]}.pkl','rb')); pl=raw['pl']
        sp=lambda i: pl[i]['spec'].split('-')[1]+('' if sum(p['spec']==pl[i]['spec'] for p in pl.values())==1 else str(i))
        return [((e['timestamp']-raw['zero'])/1000,sp(e['sourceID']),(e['targetID'],e.get('targetInstance') or 0),raw['ab'].get(e['abilityGameID']),e['abilityGameID']) for e in raw['T']['Casts','Friendlies'] if e['type']=='cast' and e['sourceID'] in pl and (e.get('targetID') or -1)>0]
    g={u:(u,0) for u in d['unit']}; out=[]
    for t,m,ff,y,p in d['rows']:
        if y in('cast_verified','cast_unverified'): out.append((t,m,p,p.get('name') or p.get('spell_name'),p.get('spell')))
    return out
if __name__=='__main__':
    v='-v' in sys.argv; T=C.Counter()
    for f in [a for a in sys.argv[2:] if a!='-v']:
        d=pickle.load(open(f,'rb')); p=pack(d)
        if not p: continue
        cr,s,((a,A),(b,B))=p; ids={k for k,x in cr}
        q=[(t,m,'A' if tg==a else 'B' if tg==b else 'o',n) for t,m,tg,n,i in casts(d,f) if s<=t<=B['dead'] and tg in ids]
        print('==',Path(f).stem,'A dies',round(A['dead']-s),'B',round(B['dead']-s),'| both stand: '+' '.join(f"{m[:5]} {c['A']}/{c['B']}/{c['o']}" for m,c in sorted({m:C.Counter(z[2] for z in q if z[1]==m and z[0]<A['dead']) for m in {z[1] for z in q}}.items())))
        for t,m,w,n in q:
            if w!='o' and t<A['dead'] and m.rstrip('0123456789') in DEAL:
                T[min(5,int(max(0,hpat(d,b,B,t)-hpat(d,a,A,t))//10)),w]+=1
        if v:
            for t0 in range(0,int(B['dead']-s)+1,6):
                z=[x for x in q if s+t0<=x[0]<s+t0+6]
                print(f"  +{t0:3d} A {hpat(d,a,A,s+t0):4.0f} B {hpat(d,b,B,s+t0):4.0f} | "+' '.join(f"{m[:5]} {c['A']}/{c['B']}/{c['o']}" for m,c in sorted({m:C.Counter(x[2] for x in z if x[1]==m) for m in {x[1] for x in z}}.items())))
    print('dealers by lead of B in health (10 percent steps): '+' '.join(f"{10*k}+: {T[k,'A']}/{T[k,'B']} {T[k,'A']/max(1,T[k,'A']+T[k,'B']):.2f}" for k in range(6)))
