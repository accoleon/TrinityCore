"""Reach and idle of the healer, both sides, without members (or a healer) on their way back from a death; ours with the damage dealers' eye line to the healer."""
import pickle,json,collections,bisect
O=pickle.load(open('sec_ours.pkl','rb')); R=pickle.load(open('sec_ref.pkl','rb')); PP={}
for s in('dd','df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
def clean(o):
    """rows with r['d'] cut to the members in play: a member that died counts again once it was within 40 yd; a healer that died the same"""
    away=set(); hx=False; out=[]
    for r in o['rows']:
        t=r['t']
        for m in r['dead']: away.add(m)
        if 'healer' in r['dead']: hx=True; continue
        if hx:
            if any(d<=40 for m,d in r['d'].items() if m not in away or m=='tank'): hx=False
            else: continue
        d={}
        for m,x in r['d'].items():
            if m in away:
                if x<=40: away.discard(m)
                else: continue
            if x>120: continue
            d[m]=x
        out.append({**r,'d':d})
    return out
def los(P):
    L=collections.defaultdict(list)
    for t,ro,f,ty,pl in P['ev']:
        if ty=='party_sight':
            d=json.loads(pl); L[ro].append((t,1 if d['what']=='end' else d['healer_los'],d['what']))
    return L
def blocked(L,m,t):
    i=bisect.bisect_right(L[m],(t,9,''))-1
    return i>=0 and L[m][i][1]==0 and t-L[m][i][0]<60000
def q(L,p): L=sorted(L); return L[int(p*(len(L)-1))] if L else float('nan')
def prep():
    for o in O: o["c"]=clean(o)
    for o in O:
        L=los(PP[(o['set'],o['run'],o['suf'])])
        for r in o['c']: r['nolos']={m for m in r['d'] if m!='tank' and blocked(L,m,r['t']+500)}
    for o in R: o['c']=clean({**o,'dead':{}})
    pickle.dump([{k:v for k,v in o.items() if k!='rows'} for o in O],open('c_ours.pkl','wb')); pickle.dump([{k:v for k,v in o.items() if k!='rows'} for o in R],open('c_ref.pkl','wb'))
    
def line(lab,rows):
    dt=[r['d']['tank'] for r in rows if 'tank' in r['d']]; dm=[d for r in rows for m,d in r['d'].items() if m!='tank']; mx=[max(r['d'].values()) for r in rows if r['d']]
    lo=[(d,m in r.get('nolos',())) for r in rows for m,d in r['d'].items() if (r['hp'].get(m) or 100)<80]
    ls=[r for r in rows if any((h or 100)<80 for m,h in r['hp'].items() if m in r['d'] or m=='healer')]
    all_=[m in r.get('nolos',()) for r in rows for m in r['d'] if m!='tank']
    def T(rs):
        b=sum(r['busy'] for r in rs)/max(1,len(rs)); return f'{b:.3f}'
    mv=[r for r in rows if (r['v'] or 0)>2]; sd=[r for r in rows if (r['v'] or 0)<=2]
    print(f"| {lab} | {len(rows)} | {q(dt,.5):.0f} / {q(dt,.9):.0f} | {q(mx,.5):.0f} / {q(mx,.9):.0f} | {sum(d>40 for d in dt)/len(dt):.1%} | {sum(d>40 for d in dm)/len(dm):.1%} | {sum(d>25 for d in mx)/len(mx):.0%} | {sum(d>40 for d in mx)/len(mx):.1%} | {sum(d>40 for d,b in lo)/max(1,len(lo)):.1%} of {len(lo)} | {sum(all_)/len(all_):.1%} | {T(rows)} | {T(ls)} | {len(mv)/len(rows):.0%} | {T(mv)} | {T(sd)} |")
if __name__=='__main__':
    prep()
    print('| side | combat s | tank yd med/p90 | farthest member med/p90 | tank >40 | others >40 | farthest >25 | farthest >40 | member <80% >40 | others no eye line | busy | busy, a member <80% | moving | busy moving | busy standing |'); print('|'+'---|'*15)
    for r in R: line(r['id']+' '+r['spec'][:12],r['c'])
    line('26582959, 0-400 s',[x for x in R[0]['c'] if x['t']<400000])
    for s in('dd','df','dg','dn'): line(s,[x for o in O if o['set']==s for x in o['c']])
    line('ours, first 400 s',[x for o in O for x in o['c'] if x['t']-o['t0']<400000])
