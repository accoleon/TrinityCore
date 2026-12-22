"""phase table of the first gathers: seconds from 'begin' of each leg's draw/join, order, where the tank stood, loss per phase"""
from g import *
import collections as C,math,sys
n=int(sys.argv[1]) if len(sys.argv)>1 else 1
for q in gathers(n):
    if q['i']!=n: continue
    R=q['R'];tk=q['tank'];b=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=q['t0']-1]
    if not b: continue
    t0=b[0]
    out=[];
    sp=[d for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='stand_plan' and t0<=t<t0+3]
    wp=[d for t,g,k,x,y,d in R if k=='pull.walk_plan' and d['result']=='planned' and t0<=t<t0+3]
    for t,g,k,x,y,d in R:
        if not t0<=t<=t0+45: continue
        if k=='pull.chain' and d['result'] in('draw','target','regroup','stand','stand_in_ground','ring','stop','skip','defer','tagged','tag','tag_late','tag_begin','stand_summoner','stand_patrol','stand_moved') or k.startswith('pull.chain') and 'tag' in d['result']:
            out.append('%.1f %s%s'%(t-t0,d['result'],':'+str(d.get('spawn_id',''))[-3:]+'@%.0f'%(d.get('distance') or 0) if 'spawn_id' in d else ''))
            if d['result']=='stand': break
    print(q['run'],q['party'],'key',q['dec'].get('key_level'),'stand',[(round(s['x']),round(s['y']),s['tags'],s['tagger']) for s in sp],'order',[w['order'] for w in wp][:1]);print('    ',' | '.join(out))
