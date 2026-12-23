"""the +21 log's creatures before The Hoardmonger: first hit, where the member hit or hitting it stood, and the nearest spawns of its entry"""
import pickle,csv,math
S=pickle.load(open('w/S.pkl','rb'))['22980036']; F=pickle.load(open('w/F.pkl','rb'))
SP=[r for r in csv.DictReader(open('/home/accoleon/wowmidnight-runtime/evidence/i1903pa/spawns.tsv'),delimiter='\t')]
def at(who,t):
    p=min(S['pos'].get(who,[(1e9,0,0)]),key=lambda q:abs(q[0]-t)); return p
print(sorted(S['pos']))
first={}
for r in sorted(S['d'],key=lambda r:r[0]):
    if r[5] not in first and r[0]<235: first[r[5]]=r
tot=0
for u,r in sorted(first.items(),key=lambda x:x[1][0]):
    e=r[6]; p=at('Blood',r[0]); h=at(r[1],r[0])
    c=sorted((round(math.hypot(float(s['x'])-p[1],float(s['y'])-p[2])),s['guid']) for s in SP if int(s['id'])==e)[:5]
    tot+=F.get(e,0); print(round(r[0]),u,e,F.get(e,0),tot,'by',r[1],r[2],'tank',tuple(map(round,p)),'hitter',tuple(map(round,h)),c)
