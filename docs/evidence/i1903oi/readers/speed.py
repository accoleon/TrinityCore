# every logged key's first gather (15 s after the start to the first Time Warp class cast or 60 s): the way spells its dealers press
import pickle,collections as C,re
T=pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl','rb')); R=re.compile(r"Shimmer|Blink|Burning Rush|Demonic Circle|Sprint|Shadowstep|Roar|Dash|Tiger's Lust|Wind Rush|Ghost Wolf|Spirit Walk|Gust|Heroic Leap|Charge|Intervene|Disengage|Cheetah|Fel Rush|Steed|Feather|Body and Soul|Death's Advance|Hover|Gateway|Roll|Vengeful Retreat|Grapple|Wild Charge|Travel Form",re.I)
A=C.defaultdict(C.Counter); N=C.Counter()
for r,k in T.items():
    for g,(s,role) in k['pl'].items():
        if 'ealer' in str(role) or 'ank' in str(role): continue
        N[s]+=1
        for n in {c[2] for c in k['casts'] if c[1]==g and 12<=c[0]<45 and R.search(c[2])}: A[s][n]+=1
for s in N: print(s,N[s],dict(A[s]))
