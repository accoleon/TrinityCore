"""pairs.py BASE CAND : the 72 open-world questers of both plays, paired by name: quests, quest experience, levels and deaths a bot, with a sign-flip test over the bots."""
import sys,sqlite3,re,datetime,random
def ms(s): return int(datetime.datetime.strptime(s,'%Y-%m-%d %H:%M:%S').timestamp()*1000)
def read(d):
    t=open(d+'/times.txt').read(); a,b=[ms(re.search(k+r' (\S+ \S+)',t)[1]) for k in ('play from','play to')]
    c=sqlite3.connect(f'file:{d}/logs/bots-events.sqlite?mode=ro',uri=True); w=f"run_id=(SELECT max(run_id) FROM run) AND t BETWEEN {a} AND {b}"
    n={g:x for g,x in c.execute("SELECT guid,name FROM bot WHERE name LIKE 'Questora%' OR name LIKE 'Highgora%'")}
    r={x:[0,0,0,0] for x in n.values()}
    for g,k,x in c.execute(f"SELECT guid,count(*),total(json_extract(payload,'$.xp')) FROM event_row WHERE {w} AND feature='quest' AND type='turned_in' GROUP BY guid"):
        if g in n: r[n[g]][0]=k; r[n[g]][1]=x
    for g,x in c.execute(f"SELECT guid,max(level)-min(level) FROM event_row WHERE {w} AND level>0 GROUP BY guid"):
        if g in n: r[n[g]][2]=x
    for g,x in c.execute(f"SELECT guid,count(*) FROM event_row WHERE {w} AND feature='death' AND type='died' GROUP BY guid"):
        if g in n: r[n[g]][3]=x
    return r
A,B=read(sys.argv[1]),read(sys.argv[2]); assert A.keys()==B.keys(); random.seed(1)
print('bots',len(A)); print('| measure | base | candidate | chance of a difference this large |\n|---|--:|--:|--:|')
for i,k in enumerate(('quests turned in','experience from quests','levels gained','deaths')):
    d=[B[n][i]-A[n][i] for n in A]; o=abs(sum(d)); N=20000
    p=sum(abs(sum(x if random.random()<.5 else -x for x in d))>=o for _ in range(N))/N
    print(f'| {k} | {sum(v[i] for v in A.values()):.0f} | {sum(v[i] for v in B.values()):.0f} | {p:.2f} |')
print('\nbots that differ by two quests or more, or by experience of 3000: quests, experience, levels, deaths of base -> candidate')
for n in sorted(A,key=lambda n:B[n][1]-A[n][1]):
    if abs(B[n][0]-A[n][0])>1 or abs(B[n][1]-A[n][1])>3000: print(' ',n,[int(x) for x in A[n]],'->',[int(x) for x in B[n]])
G={}
for n in A: G.setdefault(n[:-1],[]).append(n)
print(f'\nThe bots of one group start at one spot and share creatures and objects, so the group is the unit: {len(G)} groups, sign-flip over the groups\n\n| measure | base | candidate | groups ahead base / candidate | chance of a difference this large |\n|---|--:|--:|--:|--:|')
for i,k in enumerate(('quests turned in','experience from quests','levels gained','deaths')):
    d=[sum(B[n][i]-A[n][i] for n in g) for g in G.values()]; o=abs(sum(d)); m=len(d)
    p=sum(abs(sum(x if b>>j&1 else -x for j,x in enumerate(d)))>=o for b in range(1<<m))/(1<<m)
    print(f'| {k} | {sum(v[i] for v in A.values()):.0f} | {sum(v[i] for v in B.values()):.0f} | {sum(x<0 for x in d)} / {sum(x>0 for x in d)} | {p:.2f} |')
