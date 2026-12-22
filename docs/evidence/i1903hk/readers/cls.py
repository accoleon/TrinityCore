import pickle,math,collections as C,sys
sys.argv=['x']+sys.argv[1:]
src=open('rank2.py').read().split("print(len(gr)")[0]
exec(src)
CR={245855:2,241874:2.4,241876:2.1,241808:3.2,241809:2.9,241816:2.4,241813:1.15,241814:1.3,241911:3}
R=C.defaultdict(list)
for g in out:
    # nearest creature of the group to the victim/member at tt; whichever has dmg first
    v=N[g['v']];tt=g['tt'];mp=pos(v,tt) or (0,0)
    near=min((math.hypot(mp[0]-q['x'],mp[1]-q['y'])-(6.5+CR.get(q['entry'],2)),q['spawn_id']) for a,q in g['c'] if q['victim']==g['v'])
    p=g['pre'][:1]
    g['over']=near[0]
    if p and (p[0][1]!=v) : how='other:'+names[p[0][1]][:7]+' %s'%p[0][3].get('spell')
    elif p and near[0]>1: how='spell %s'%p[0][3].get('spell')
    elif near[0]<=1.5: how='walk'+(' spell %s'%p[0][3].get('spell') if p else '')
    else: how='far, no damage'
    print('%s %5.0f %-11s %d over=%5.1f deaths=%d prev=%d %s'%(g['s'],(tt-K[g['s']])/1000,g['v'][:-2],g['d']['spawn_id'],near[0],g['deaths'],g['prev'],how))
    R[how.split(' ')[0]].append(g)
for k,v in R.items():print(k,len(v),'deaths',sum(g['deaths'] for g in v))
