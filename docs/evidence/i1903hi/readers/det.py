import pickle,sys,json
from gcd import SETS
f,n,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
for k in pickle.load(open(f+'.pkl','rb')).values():
    if k['name']!=n: continue
    g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=SETS[f][n]
    for q,gg,ty,x,y,d in k['rows']:
        if gg==g and a<=q-t0<=b and ty not in('heal.done','damage.white','facing.melee_side_facing','owner.claim','owner.release'):
            if ty=='damage.done': print('%.2f hit %s %s %s'%(q-t0,d['spell'],d['target_guid'][-3:],d['target'][:12])) if d['kind']!='periodic' and '-v' in sys.argv else None; continue
            print('%.2f %s (%.0f,%.0f) %s'%(q-t0,ty,x or 0,y or 0,json.dumps({a:b for a,b in d.items() if b not in(0,'',False,None) and a not in('group','instance_id','site','target_guid','group')})[:330]))
