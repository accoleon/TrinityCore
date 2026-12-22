# window.py <pickle> [end: seconds after the second stand, default 60]: member-started trash fights from the key's start to the second
# gather's stand + end, by cause; a walk = the member stood within the creature's aggro radius (+1.5 yd) and no damage row came first
import sys,math,collections as C
end=int(sys.argv[2]) if len(sys.argv)>2 else 60
a=sys.argv[1];sys.argv=['x',a]
exec(open('rank2.py').read().split("print(len(gr)")[0])
CR={245855:2,241874:2.4,241876:2.1,241808:3.2,241809:2.9,241816:2.4,241813:1.15,241814:1.3,241911:3}
first=C.defaultdict(list);W={}
for t,g,k,x,y,z,d in rows:
    if g in names and k=='pull.stand_pack' and d.get('stand') and names[g].startswith('Viadok') and sfx(g) in K and t>K[sfx(g)]:
        L=first[sfx(g)];L.append((t,d['tank_x'],d['tank_y']))
for s,L in first.items():
    two=next((q for q in L if math.hypot(q[1]-L[0][1],q[2]-L[0][2])>60),None)
    if two:W[s]=two[0]+end*1000
tot=C.Counter();sp=C.Counter();dth=C.Counter()
for g in out:
    s=g['s']
    if s not in W or g['tt']>W[s]:continue
    v=N[g['v']];mp=pos(v,g['tt']) or (0,0);p=g['pre'][:1]
    near=min(math.hypot(mp[0]-q['x'],mp[1]-q['y'])-(6.5+CR.get(q['entry'],2)) for _,q in g['c'] if q['victim']==g['v'])
    how='walk' if near<=1.5 and not p else 'area %s'%p[0][3].get('spell') if p else 'far'
    if near<=1.5 and p:how='area_or_walk %s'%p[0][3].get('spell')
    tot[how.split()[0]]+=1;dth[how.split()[0]]+=g['deaths'];sp[g['d']['spawn_id'],how]+=1
print(a,len(W),'parties with a second stand;',dict(tot),'deaths within 60 s',dict(dth),'; deaths in the window',sum(K[s]<=q<=W[s] for s in W for q in dead[s]))
for k,v in sp.most_common():print('  ',v,*k)
