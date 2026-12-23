"""joins.py: every gather of the keys: the creatures planned, at the stand, who joined and by what, the chances the rows give, the deaths."""
import pickle,json,collections as C,sys,re,statistics as S
import os
R=os.environ.get('PK','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p/'); OUTF=os.environ.get('OF','/tmp/qx/joins.pkl')
PAT=C.Counter(); POS=C.defaultdict(list); KEYS=sys.argv[1].split(',') if len(sys.argv)>1 else 'aa ab ac ad ba bb bc bd'.split()
Ps=[pickle.load(open(R+k+'.pkl','rb')) for k in 'aa ab ac ad ba bb bc bd'.split()]
for P in Ps:
    for e in P['ev']:
        if e[2]=='pull' and e[3]=='engaged' and e[4].get('spawn_id'): POS[e[4]['spawn_id']].append((e[4]['x'],e[4]['y']))
        if e[2]=='pull' and e[3]=='capacity' and e[4].get('patrols'):
            for x in e[4]['patrols'].split(','): PAT[int(x.split(':')[0])]+=1
def roams(sp):
    p=POS[sp]
    return sp in PAT or (len(p)>1 and max(abs(a[0]-b[0])+abs(a[1]-b[1]) for a in p for b in p)>9)
OUT=[]
for P in Ps:
    if P['s'] not in KEYS: continue
    ev=[e for e in P['ev'] if e[0]<3000]; mem=P['mem']; tank=[g for g,x in mem.items() if x=='Blood'][0]
    first={}
    for e in ev:
        if e[2]=='damage' and e[3]=='done': first.setdefault(e[4].get('target_guid'),(e[0],mem.get(e[1]),e[4]['spell']))
    pulls=[e for e in ev if e[2]=='pull']; tick=[e for e in pulls if e[3]=='stand_pack']
    died=[(e[0],mem.get(e[1]),e[4].get('killer_entry')) for e in ev if e[2]=='death' and e[3]=='died']
    boss=[(a,b or 9e9,n) for n,a,b,*_ in P['enc']]
    # a gather: chain begin until the next begin
    begins=[e for e in pulls if e[3]=='pull' and e[4].get('result')=='pulling']
    for i,b in enumerate(begins):
        t0=b[0]; t1=begins[i+1][0] if i+1<len(begins) else 3000
        ch=[e for e in pulls if t0-1<=e[0]<t1 and e[3]=='chain']
        beg=[e[4] for e in ch if e[4]['result']=='begin']
        gat=[(e[0],e[4]) for e in ch if e[4]['result']=='gathered']
        dec=[e[4] for e in pulls if t0-1<=e[0]<t1 and e[3]=='capacity' and e[4].get('result')=='decide']
        car=[e[4] for e in pulls if t0-1<=e[0]<t0+1 and e[3]=='carry' and e[4].get('result')=='fits']
        cg=any(e[3]=='carry' and e[4].get('result')=='gather' for e in pulls if t0-1<=e[0]<t1)
        eng=[(e[0],e[4]) for e in pulls if t0<=e[0]<t1 and e[3]=='engaged']
        extra=[]
        for t,d in eng:
            if d['in_pack'] or d['entry'] in (241812,244100,246404): continue
            sp=d['spawn_id']; f=first.get(d['guid']); near=[k for k in tick if t-1.2<=k[0]<=t+.1]
            vic={x.split(':')[3] for k in near for x in k[4]['far'].split(';') if x.startswith(str(d['entry'])+':')}
            if not sp: why='summon'
            elif f and f[0]<=t+.02 and 'Risen Ghoul' not in vic: why=f'strike {f[1]} {f[2]}'
            elif 'Risen Ghoul' in vic: why='ghoul'
            elif roams(sp): why='patrol'
            else: why='proximity '+(d.get('victim') or '')[:4]
            extra.append((round(t-t0),d['entry'],sp,why))
        dd=[x for x in died if t0<=x[0]<t1]; bs=[n for a,z,n in boss if a<t1 and z>t0]
        OUT.append(dict(key=P['s'],lv=P['lv'],t=t0,t1=t1,first=b[4]['entry'],pack=b[4]['pack'],plan=beg[0]['living'] if beg else b[4]['pack'],stand=gat[-1][1]['alive'] if gat else None,joined=gat[-1][1]['joined'] if gat else None,
            route=dec[0]['route_pulls'] if dec else '',chance=dec[0]['proj_death_chance'] if dec else None,mem=dec[0]['members'] if dec else '',maxc=dec[0]['max_death_chance'] if dec else None,why=dec[0]['reason'] if dec else '',carry=cg,cf=[(round(c['chance'],2),round(c['added_chance'],2)) for c in car],extra=extra,died=dd,boss=bs,
            tstand=gat[-1][0] if gat else None))
pickle.dump(OUT,open(OUTF,'wb'))
if __name__=='__main__':
    for o in OUT:
        x=[a for a in o['extra'] if a[3]!='summon']; ns=len(o['extra'])-len(x)
        print(f"{o['key']} {o['lv']} {o['t']:6.0f} {'carry' if o['carry'] else o['route'] or '-':22} plan {o['plan']:2} stand {o['stand']} joined {o['joined']} chance {'%.2f'%o['chance'] if o['chance'] is not None else ' -- '} {o['why']} {o['cf'] or ''} summons {ns} | {'; '.join(f'+{a[0]}s {a[1]}/{a[2]} {a[3]}' for a in x)} | died {[(round(d[0]),d[1],d[2]) for d in o['died']] or ''} {'boss '+','.join(o['boss']) if o['boss'] else ''}")
