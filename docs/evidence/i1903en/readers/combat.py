"""Members revived at the entrance that are in combat again with nobody near (Combat.rotation.engage 'attacked' without a name): their own periodic damage or healing, or an
assist, in the 2 s before."""
import sqlite3,json,collections
C=collections.Counter(); S=collections.Counter(); K=0
for s in('df','dg','dn','dd'):
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True); bots={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
    for r,t,g in c.execute("select run_id,t,guid from event where subsystem='Combat' and feature='rotation' and type='engage' and map=2825 and payload like '%\"entry\":0,%' and payload like '%attacked%' and x between 4405 and 4490 and y between -4935 and -4905").fetchall():
        K+=1; w=set()
        for f,ty,p in c.execute("select feature,type,payload from event where guid=? and t between ? and ? and run_id=? and feature in('damage','heal','rotation') and type in('done','taken','cast_verified','cast_unverified')",(g,t-2000,t+50,r)):
            d=json.loads(p)
            if f=='damage' and ty=='done' and d.get('target_entry'): w.add('own damage on a creature'); S[(bots[g][1],d['spell'])]+=1
            if f=='heal' and ty=='done' and d.get('target')!=bots[g][0]: w.add('own healing on a member'); S[(bots[g][1],'heal',d['spell'])]+=1
            if f=='damage' and ty=='taken' and d.get('source_entry'): w.add('hit by a creature')
            if ty.startswith('cast_'): S[(bots[g][1],'cast',d['spell'])]+=1; w.add('own cast '+('on another member' if d.get('target') not in(None,bots[g][0]) else 'on itself or untargeted'))
        C[(bots[g][1],tuple(sorted(w)) or ('nothing logged',))]+=1
print(K)
for k,v in C.most_common(30): print(v,k)
print(S.most_common(25))
