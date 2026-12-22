"""One archive's numbers for the healer's reach. usage: party.py NAME   (NAME.sqlite, the decompressed archive, in the current directory; load.py and sec.py beside this file)"""
import sys,os,subprocess,pickle,json,sqlite3,collections
here=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,here); import sec
s=sys.argv[1]
if not os.path.exists(f'p_{s}.pkl'): subprocess.run([sys.executable,f'{here}/load.py',s],check=True,stdout=subprocess.DEVNULL)
sec.ours=True
W=collections.defaultdict(list); c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
for r,i,a,b in c.execute('select run_id,instance_id,opened_ms,ended_ms from encounter where map=2825'): W[(r,i)].append((a,b or 1<<62))
def clean(rows):
    away=set(); hx=False
    for r in rows:
        away|=r['dead']
        if 'healer' in r['dead']: hx=True; continue
        if hx:
            if any(d<=40 for m,d in r['d'].items() if m not in away or m=='tank'): hx=False
            else: continue
        d={}
        for m,x in r['d'].items():
            if m in away:
                if x<=40: away.discard(m)
                else: continue
            if x<=120: d[m]=x
        yield {**r,'d':d}
A={'trash':[],'boss':[]}; total=0; hop=collections.Counter(); moves=collections.Counter(); parties=0
for P in pickle.load(open(f'p_{s}.pkl','rb')):
    if not P['fight']: continue
    parties+=1
    for k in P['hp']: P['hp'][k]=[(a,b or 0,m) for a,b,m in P['hp'][k]]
    B,_=sec.our_casts(P); rows=sec.table(P['t0'],max(P['fight']),P['fight'],P['pos'],P['hp'],B,sec.deaths(P)); total+=len(rows)
    for r in clean(rows):
        if r['d']: A['boss' if any(a<=r['t']<=b for a,b in W[(P['run'],P['inst'])]) else 'trash'].append(r)
    for t,ro,f,ty,pl in P['ev']:
        if f=='navlink' and ty=='cross':
            d=json.loads(pl)
            if d['result']=='timed_out': hop['combat' if 'combat' in (d.get('use_fail') or '') else 'other']+=1
        if ro=='healer' and f=='spacing' and '"rule":"stand"' in pl:
            d=json.loads(pl); moves[('boss ' if d.get('boss') else 'trash ')+d['reason']]+=1
print(f'{s}: {parties} parties, combat {total} s, of them the healer dead or not back yet {total-sum(map(len,A.values()))} s ({1-sum(map(len,A.values()))/total:.1%})')
for k,R in A.items():
    if not R: continue
    F=sorted(max(r['d'].values()) for r in R); T=sorted(r['d']['tank'] for r in R if 'tank' in r['d']); L=[r for r in R if any((r['hp'].get(m) or 100)<80 for m in r['d'])]
    print(f"{k}: {len(R)} s | tank med {T[len(T)//2]:.0f} | farthest med {F[len(F)//2]:.0f} p90 {F[int(len(F)*.9)]:.0f} | >35 {sum(x>35 for x in F)/len(F):.1%} | >40 {sum(x>40 for x in F)/len(F):.1%} | one below 80% >40 {sum(any(d>40 and (r['hp'].get(m) or 100)<80 for m,d in r['d'].items()) for r in L)/max(1,len(L)):.1%} | busy {sum(r['busy'] for r in R)/len(R):.3f}")
print('use link hops timed out:',dict(hop),'| healer stand moves:',dict(moves))
