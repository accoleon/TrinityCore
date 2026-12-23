"""far refusals: seconds from 3 or fewer living to the end of the fight, and the walk after it"""
import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pd/tree/docs/evidence/i1903nt/readers'); sys.dont_write_bytecode=True
import mj,causes,re,collections as C
tot=C.Counter()
for P in mj.load('/tmp/pk',['aa','ab','ac','ad']):
    _,st=causes.run(P,False); s=P['s']; ev=P['ev']; L=[(e[0],e[4]) for e in ev if e[2:4]==('pull','leftover')]
    fi={};la={};en={};hp=C.Counter()
    for e in ev:
        if e[2]=='damage' and e[3] in('done','white') and e[4].get('target_guid') and (e[4].get('target_entry') or 0)>200000:
            g=e[4]['target_guid']; fi.setdefault(g,e[0]); la[g]=e[0]; en[g]=e[4]['target_entry']
    for i,(a,b,k,why) in enumerate(st):
        last=None
        for t,d in L:
            if t>a+1: break
            r=d.get('result')
            if r=='refused' and d['why']!='not_asked': last=(t,d['why'],d.get('beside_yd') or 0)
            elif r in('overlap','joined'): last=(t,'after '+r,0)
        if not last or ':far' not in last[1] or a-last[0]>80: continue
        few=a
        for j in range(int(a)-1,int(a)-60,-1):
            n=sum(1 for g in fi if fi[g]<=j<la[g] and en[g] not in(246591,245567,248666))
            if n>3: break
            few=j
        walk=last[2]/7; got=min(a-few,walk,b-a); tot[s]+=got
        print(s,round(a),last[1],'%.0f yd'%last[2],'3 or fewer from %.0f s before the end; walk %.0f, stretch %.0f; saved at most %.0f'%(a-few,walk,b-a,got))
print(dict(tot))
