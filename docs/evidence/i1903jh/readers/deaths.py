"""deaths.py RUN..: each death of the read stretch by the source that took the most health in its last 6 s"""
from common import *
for run in sys.argv[1:]:
    A=C.Counter(); L=0
    for (R,s),P in load(run).items():
        ro=roles(P); dm=[(t,g,json.loads(p)) for t,g,k,p,x,y in P['ev'] if k=='damage.taken']
        for t,g,k,p,x,y in P['ev']:
            if k!='death.died': continue
            B=C.Counter()
            for u,h,d in dm:
                if h==g and t-6000<=u<=t+100: B[d.get('source_entry'),d.get('spell') or d.get('spell_id') or 'melee']+=100*d['health_removed']/d['max_hp']
            top=B.most_common(1)[0][0] if B else (0,'?')
            lives=not any(k2=='death.died' and ro[g2]=='tank' and t-25000<=t2<=t for t2,g2,k2,p2,x2,y2 in P['ev'])
            L+=ro[g]!='tank' and top[1]=='melee' and lives
            A['tank' if ro[g]=='tank' else 'member','%s/%s'%B.most_common(1)[0][0] if B else '?']+=1
    m=sum(v for k,v in A.items() if k[0]=='member' and k[1].endswith('melee'))
    print(run,'deaths',sum(A.values()),'members to melee',m,'of them while the tank lived',L,'members to Feast of Misery',A['member','245855/1238725'],'to Razor Dive',A['member','241816/1238439'],A.most_common())
