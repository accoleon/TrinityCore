"""Why the healer did not reach a member at a Feast's first tick: 62 member-casts of 1992 (i1903dd, df, dn), of them the 16 whose death every answer leaves."""
import pickle,json,collections,sec,bisect
S=pickle.load(open('state.pkl','rb')); PP={}
for s in('dd','df','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
O={(o['set'],o['run'],o['suf']):o for o in pickle.load(open('sec_ours.pkl','rb'))}
def reach(z): return (z['dist'] or 0)<=40 and any(-6.9<=c[0]<0 for c in z['casts'])
c=collections.Counter(); c16=collections.Counter(); f=collections.defaultdict(set)
for z in S:
    if reach(z): continue
    k=(z['set'],z['run'],z['party']); o=O[k]; P=PP[k]; t0=z['t0']
    D=[x for x in o['dead'].get('healer',()) if x[0]<t0]
    last=D[-1] if D else None
    own=[t for t,ro,ff,ty,pl in P['ev'] if ro=='healer' and ff=='rotation' and ty in('cast_verified','cast_unverified') and t<t0]
    m={'Druid':'feral','Warrior':'arms','Rogue':'outlaw'}[z['cls']]
    M=[x for x in o['dead'].get(m,()) if x[0]<t0]
    if last and not any(last[0]+1500<t for t in own) : w='healer lies dead'
    elif last and (z['dist'] or 0)>60: w='healer died, runs back from the entrance'
    elif M and (z['dist'] or 0)>60: w='member died, runs back or fights apart'
    elif (z['dist'] or 0)>60: w='party parted, no death'
    elif (z['dist'] or 0)>40: w='40-60 yd'
    else: w='in reach, casts nothing'
    c[w]+=1; f[w].add((k,t0)); 
    if z['logged'] and not z['saved']: c16[w]+=1
    if w in('40-60 yd','in reach, casts nothing','party parted, no death'): print('  ',w,k,m,round((t0-P['t0'])/1000),z['dist'],z['casts'][:9],'dead' if z['dead'] else '')
print('cause | member-casts | Feasts | of the 16')
for w,n in c.most_common(): print(w,'|',n,'|',len(f[w]),'|',c16[w])
