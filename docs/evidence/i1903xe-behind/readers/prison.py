import sys,pickle
from held import W
a,l=sys.argv[1].split('-');lo,hi=map(float,sys.argv[2:4])
S=next(S for S in pickle.load(open(W+f'keys-{a}.pkl','rb')) if S['label']==l);nm={m[0]:m[1] for m in S['members'].values()}
from collections import OrderedDict
last=None;n=0
for x in S['ev']:
    if lo<=x[0]<=hi and x[3]=='order' and x[4].get('kind')=='target' and x[4].get('state') in('issued','accepted','refused','cancelled','dropped','landed','fired'):
        d=x[4];k=(d['bot'],d['target_guid'],d['state'],d['reason'])
        if d['target_entry']==246591 or '-all' in sys.argv:
            if n<60: print('%.1f'%x[0],nm.get(d['bot']),d['target'],d['target_guid'],d['state'],d['reason'],{q:d[q] for q in d if q not in('bot','target','target_guid','state','reason','kind','party','target_entry','order_id','spell','spell_name')})
            n+=1
dl={}
for r in S['dealt']:
    if lo<=r[0]<=hi and r[3]==246591: dl.setdefault((r[2]),[]).append((round(r[0],1),S['members'][r[1]][1],round(r[5]/1e3)))
for u,v in dl.items(): print('struck',u,S['unit'].get(u),len(v),v[:3],v[-2:],'at',[ (round(q[1]),round(q[2]),round(100*q[3]/q[4])) for q in S['pos'].get(u,[])][:1])
