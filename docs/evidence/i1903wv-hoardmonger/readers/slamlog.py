"""slamlog.py: every Earthshatter/Bonespike Slam of the stored logs (logs/*.pkl): whom the boss faces as the cast begins and lands, who is struck, for what share of its health, where each role stands"""
import pickle,glob,math,collections,statistics as S,sys
SL=(1234021,1235129); C=collections.Counter(); rows=[]
near=lambda T,t,tol:min((q for q in T if abs(q[0]-t)<=tol),key=lambda q:abs(q[0]-t),default=None)
def lin(T,t,gap=3):
    a=max((q for q in T if q[0]<=t),default=None,key=lambda q:q[0]); b=min((q for q in T if q[0]>t),default=None,key=lambda q:q[0])
    if not a or not b or b[0]-a[0]>gap: return None
    u=(t-a[0])/(b[0]-a[0]); return (a[1]+u*(b[1]-a[1]),a[2]+u*(b[2]-a[2]))
dif=lambda a,b:abs((a-b+math.pi)%(2*math.pi)-math.pi)
q=lambda v:(len(v),*[round(x,2) for x in (S.median(v),*S.quantiles(v,n=10)[::8],min(v),max(v))]) if len(v)>2 else v
if __name__=='__main__':
    cal=[]
    for f in sorted(glob.glob('logs/*.pkl')):
        d=pickle.load(open(f,'rb')); pl=d['players']; act=d['actors']
        bk=[k for k in d['pos'] if k.split('.')[0].isdigit() and act.get(int(k.split('.')[0]),('',))[0]=='The Hoardmonger']
        if not bk: continue
        BT=sorted(s for k in bk for s in d['pos'][k]); tr={p:sorted(d['pos'].get(f'{p}.0',[])) for p in pl}
        tank=[p for p in pl if pl[p]['role']=='tank'][0]
        for s in BT[::40]:
            a=lin(tr[tank],s[0],2)
            if a and math.dist(a,s[1:3])>2: cal.append(dif(math.atan2(a[1]-s[2],a[0]-s[1]),s[3]))
        ec=sorted((e['t'],e['type'],e['abilityGameID']) for e in d['EnemyCasts'] if e['abilityGameID'] in SL+(1235125,1234681))
        for i,(t,ty,ab) in enumerate(ec):
            if ab not in SL or ty!='begincast': continue
            land=next((x[0] for x in ec[i+1:] if x[2]==ab and x[1]=='cast' and x[0]-t<4.5),None)
            if not land: C['no landing']+=1; continue
            bel=max((x[0] for x in ec if x[1]=='cast' and x[2] in(1235125,1234681) and x[0]<t),default=None)
            fs=[(round(s[0]-t,2),s) for s in BT if t-.1<=s[0]<=land+.15]
            r=dict(rid=d['rid'],ab=ab,t=t,land=land,sinceb=land-bel if bel else None,f0=fs[0][1][3] if fs else None,f1=fs[-1][1][3] if fs else None,n=len(fs),turn=max((dif(a[1][3],b[1][3]) for a in fs for b in fs[-1:]),default=None),pl={})
            for p in pl:
                o={'role':pl[p]['role'],'spec':pl[p]['spec']}
                for nm,tt in(('b',t),('l',land)):
                    bo=near(BT,tt,.6); a=lin(tr[p],tt)
                    if bo and a: o[nm]=(math.dist(a,bo[1:3]),dif(math.atan2(a[1]-bo[2],a[0]-bo[1]),r['f0'] if nm=='b' and r['f0'] is not None else r['f1'] if r['f1'] is not None else bo[3]))
                h=[e for e in d['DamageTaken'] if e['abilityGameID']==ab and e.get('targetID')==p and land-.3<=e['t']<=land+1.2]
                if h: o['hit']=sum(e.get('amount',0) for e in h); o['abs']=sum(e.get('absorbed',0) or 0 for e in h); o['unm']=sum(e.get('unmitigatedAmount',0) or 0 for e in h); o['max']=max(e.get('maxHitPoints',0) for e in h)
                r['pl'][p]=o
            rows.append(r)
    pickle.dump(rows,open('slamlog.pkl','wb'))
    print('facing calibration (melee, boss to tank), median rad',q(cal))
    print('slams',len(rows),collections.Counter(r['ab'] for r in rows),dict(C),'logs',len({r['rid'] for r in rows}))
    print('begin to landing s',q([r['land']-r['t'] for r in rows]),'after the last bellow s',q([r['sinceb'] for r in rows if r['sinceb']]))
    print('turn of the boss within the cast',q([r['turn'] for r in rows if r['turn'] is not None]))
    aim=collections.Counter(); aimd=[]
    for r in rows:
        c=[(o['b'][1],o['role']) for o in r['pl'].values() if 'b' in o]
        if r['f0'] is None or len(c)<4: continue
        m=min(c); aim[m[1] if m[0]<.25 else 'nobody within 0.25 rad']+=1
        t=[o['b'] for o in r['pl'].values() if o['role']=='tank' and 'b' in o]
        if t: aimd.append(t[0][1])
    print('faced as the cast begins (nearest in angle)',dict(aim)); print('angle from facing to tank at the begin',q(aimd),'over 0.35 rad',sum(a>.35 for a in aimd))
    for role in('tank','healer','dps'):
        O=[o for r in rows for o in r['pl'].values() if o['role']==role]
        for nm,l in(('b','begin'),('l','landing')):
            v=[o[nm] for o in O if nm in o]
            print(role,l,'yd',q([x[0] for x in v]),'angle',q([x[1] for x in v]),'in the 120 deg cone',sum(x[1]<=math.pi/3 for x in v),'of',len(v))
        H=[o for o in O if 'hit' in o]; print(role,'struck',len(H),'of',len(O),'health share',q([ (o['hit'])/o['max'] for o in H if o['max']]),'with absorb',q([(o['hit']+o['abs'])/o['max'] for o in H if o['max']]))
