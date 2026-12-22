"""Every healer ground escape of the archives (a new owner claim starts one): the walk asked, the victim's distance at the spot, resting creatures it woke (pull.add link none, the healer nearest) and the healer's death within 15 s."""
import sqlite3,json,collections,math,sys
tot=collections.Counter(); L=[]
for s in ['dd','df','dg','dn']:
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
    b={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
    H=[g for g,(n,k) in b.items() if k==7]
    for h in H:
        suf=b[h][0][-2:]; mem=[g for g,(n,k) in b.items() if n[-2:]==suf]
        rows=c.execute(f"select run_id,t,guid,type,x,y,payload from event where map=2825 and ((guid={h} and subsystem='Combat' and feature='avoid' and type='hazard') or (guid={h} and subsystem='Combat' and feature='death' and type='died') or (guid in ({','.join(map(str,mem))}) and subsystem='Group' and feature='pull' and type='add')) order by t,id").fetchall()
        last=None
        for r,t,g,ty,x,y,p in rows:
            q=json.loads(p)
            if ty=='hazard':
                if q.get('what')=='ground' and q.get('spot_x') is not None and x is not None:
                    d=math.dist((x,y),(q['spot_x'],q['spot_y']))
                    e=dict(s=s,r=r,suf=suf,t=t,d=d,v=q.get('victim_yd'),spell=q['spell'],safe=q.get('safe'),cand=q.get('candidates'),x=x,y=y,sx=q['spot_x'],sy=q['spot_y'],hx=q.get('hazard_x'),hy=q.get('hazard_y'),rad=q.get('radius'),adds=[],died=None); 
                    if last and last['r']==r and t-last['t']<400: continue
                    L.append(e); last=e
            elif last and last['r']==r and t-last['t']<=15000:
                if ty=='add' and q['link']=='none' and t-last['t']<=8000: last['adds'].append((q['name'],q['spawn_id'],q['nearest_member_yd'],q['tank_yd'],q['x'],q['y'],t))
                if ty=='died': last['died']=(t-last['t'])/1000
import pickle; pickle.dump(L,open('esc.pkl','wb'))
bk=lambda d: '<6' if d<6 else '6-12' if d<12 else '12-20' if d<20 else '20-30' if d<30 else '30+'
T=collections.defaultdict(collections.Counter)
for e in L:
    k=(bk(e['d'])); T[k]['n']+=1; T[k]['adds']+=bool(e['adds']); T[k]['died15']+=e['died'] is not None; T[k]['both']+=bool(e['adds']) and e['died'] is not None
print(len(L)); 
for k in ['<6','6-12','12-20','20-30','30+']: print(k,dict(T[k]))
print(collections.Counter(e['spell'] for e in L).most_common(12))
far=[e for e in L if e['d']>=20]; print('far victim_yd',collections.Counter(round((e['v'] or -1)//4*4) for e in far).most_common(12)); print('near victim_yd',collections.Counter(round((e['v'] or -1)//4*4) for e in L if e['d']<12).most_common(12))
print('far by set',collections.Counter((e['s'],e['r']) for e in far))
