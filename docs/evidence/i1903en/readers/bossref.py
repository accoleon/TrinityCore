"""Where the healer stands in boss fights: distance to the tank and to the farthest member, the references' pulls (record 'pulls', fight_start_s .. fight_end_s) beside ours."""
import refs,pickle,sqlite3,collections
def q(L,k): L=sorted(L); return L[int(len(L)*k)] if L else 0
def line(n,rows):
    T=[r['d']['tank'] for r in rows if 'tank' in r['d']]; F=[max(r['d'].values()) for r in rows if r['d']]
    if F: print(f"{n:44s} {len(rows):5d} s | tank med {q(T,.5):.0f} p10 {q(T,.1):.0f} p90 {q(T,.9):.0f} | tank within 32 yd {sum(x<32 for x in T)/len(T):.0%} | farthest med {q(F,.5):.0f} p90 {q(F,.9):.0f} | >40 {sum(x>40 for x in F)/len(F):.1%}")
A=[]
for o in pickle.load(open('sec_ref.pkl','rb')):
    R=refs.get(o['id']); ps=[p for p in (R.record or {}).get('pulls') or [] if p.get('boss')]
    if not ps: print(o['id'],'no boss pulls in the record'); continue
    if o is None: continue
    for p in ps:
        lo=p.get('fight_start_s'); hi=p.get('fight_end_s') or p.get('fight_stop_s')
        if lo is None or hi is None: print('keys',sorted(p)); break
        w=[r for r in o['rows'] if lo*1000<=r['t']<hi*1000]; A+=[(o['spec'],r) for r in w]
        if o['id']=='26582959': line(f"{o['id']} {p['boss']}",w)
line('all references',[r for _,r in A]); line('Restoration Shaman references',[r for s,r in A if 'Resto' in s])
import t2,keep as K
W=collections.defaultdict(list); NM={}
for s in('dd','df','dg','dn'):
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
    for r,i,a,b,n in c.execute('select run_id,instance_id,opened_ms,ended_ms,name from encounter where map=2825'): W[(s,r,i)].append((a,b or 1<<62,n))
B=collections.defaultdict(list)
for o in K.ALL:
    P=K.PP[(o['set'],o['run'],o['suf'])]
    for r in t2.clean(o):
        for a,b,n in W.get((o['set'],o['run'],P['inst']),()):
            if a<=r['t']<=b: B[n].append(r)
for n,r in B.items(): line('ours '+n,r)
