import pickle,collections as C,math,sys
src=sys.argv[1] if len(sys.argv)>1 else 'pr3.pkl'
names,rows=pickle.load(open(src,'rb'))
sfx=lambda g:names[g][-2:]
N={v:k for k,v in names.items()}
K={};by=C.defaultdict(list);dead=C.defaultdict(list);dmg=C.defaultdict(list);eng=[];kill={}
for r in rows:
    t,g,k,x,y,z,d=r
    if g not in names:continue
    by[g].append(r)
    if k=='run.keystone' and d.get('result')=='running':K.setdefault(sfx(g),t)
    if k=='death.died':dead[sfx(g)].append(t)
    if k in('damage.done','damage.pet_white','damage.white') and d.get('target_guid'):dmg[sfx(g),d['target_guid']].append((t,g,k,d))
    if k=='pull.engaged':eng.append((t,sfx(g),d))
import bisect
def win(g,a,b):
    L=by[g];ks=T[g];return L[bisect.bisect_left(ks,a):bisect.bisect_right(ks,b)]
T={g:[r[0] for r in L] for g,L in by.items()}
def pos(g,t):
    L=[r for r in win(g,t-1500,t+300) if r[3]]
    return (L[-1][3],L[-1][4]) if L else None
# groups of starts
gr=[]
for t,s,d in eng:
    if not d['spawn_id'] or d['in_pack'] or s not in K or t<K[s]:continue
    if d['entry'] in(241812,):continue
    if gr and any(g['s']==s and t-g['t1']<1200 for g in gr[-6:]):
        g=[g for g in gr[-6:] if g['s']==s and t-g['t1']<1200][-1]
        g['c'].append((t,d));g['t1']=t;continue
    gr.append(dict(t=t,t1=t,s=s,c=[(t,d)]))
out=[]
for g in gr:
    # first: the creature first attacked/aggroed; victim of first row
    t=g['t'];s=g['s']
    vs=[d['victim'] for _,d in g['c']];
    mem=[(tt,d) for tt,d in g['c'] if not d['victim'].startswith('Viadok')]
    if not mem:g['kind']='tank';continue
    tt,d=mem[0];v=N[d['victim']]
    # damage done before engaged on any creature of the group, by whom
    pre=sorted((a,b,c,e) for _,q in g['c'] for a,b,c,e in dmg[s,q['guid']] if tt-6000<=a<=tt+100) if 0 else sorted([(a,b,c,e) for _,q in g['c'] for a,b,c,e in dmg[s,q['guid']] if tt-6000<=a<=tt+100],key=lambda r:r[0])
    # movement
    W=win(v,tt-5000,tt+50)
    mv=[(r[0],r[2],r[6].get('caller') or r[6].get('owner') or r[6].get('name') or r[6].get('why') or r[6].get('phase') or r[6].get('result')) for r in W if r[2] in('steer.leg','owner.claim','encounter.move_ability','follow.stop','encounter.move','carry.round','owner.release')]
    p=pos(v,tt);dist=p and math.hypot(p[0]-d['x'],p[1]-d['y'])
    dc=sum(tt<=q<=tt+60000 for q in dead[s])
    pd=sum(tt-20000<=q<tt for q in dead[s])
    prev=[a for a,ss,q in eng if ss==s and q['guid']==d['guid'] and a<tt-1500]
    g.update(kind='member',v=d['victim'],tt=tt,d=d,dist=dist,mv=mv,pre=pre,deaths=dc,predead=pd,prev=len(prev),all=len(g['c']))
    out.append(g)

print(len(gr),'starts',len(out),'by a member')
from collections import Counter
MV=('steer.leg','owner.claim','owner.release','encounter.move_ability','follow.stop','carry.round','controller.order','controller.guard_caster','target.assist','rotation.interrupt','spacing.posture','gate.pick','gate.use','timeline.kick_step_in','rotation.engage','rotation.cast','avoid.hazard','controller.priority_enemy')
def short(r):
    k=r[2];d=r[6];o=k.split('.')[1]
    for q in('caller','owner','what','kind','state','phase','name','step','why','reason','target','entry','spell'):
        if d.get(q) not in(None,'',0):o+=' '+str(d[q])[:26]
    if k=='steer.leg':o+=' ->(%.0f,%.0f)'%(d['dst_x'],d['dst_y'])
    return o
for g in out:
    d=g['d'];v=N[g['v']];tk=N['Viadok'+g['s']];tt=g['tt'];p=g['pre'][:1];tp=pos(tk,tt);mp=pos(v,tt)
    f=lambda q:q and '(%.0f,%.0f)'%q
    print('== %s %.0fs %s %s:%d n=%d dist=%s victim_at=%s creature=(%.0f,%.0f) tank=%s dead60=%d prev=%d first_dmg=%s'%(g['s'],(tt-K[g['s']])/1000,g['v'][:-2],d['name'],d['spawn_id'],g['all'],g['dist'] and round(g['dist']),f(mp),d['x'],d['y'],f(tp),g['deaths'],g['prev'],' '.join('%s %s %s %.1f'%(names[b][:6],c.split('.')[1],(e.get('spell'),e.get('kind')),(a-tt)/1000) for a,b,c,e in p)))
    last=None
    for r in win(v,tt-9000,tt+100):
        if r[2] not in MV:continue
        l=short(r)
        if l==last:continue
        last=l;print('   %.1f %s %s'%((r[0]-tt)/1000,f((r[3],r[4])) if r[3] else '',l[:150]))
pickle.dump(out,open('out.pkl','wb'))
