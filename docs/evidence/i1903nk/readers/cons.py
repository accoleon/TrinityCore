"""cons.py: healthstone and healing potion rows of all members from 20 s before the first bellow to 10 s after the last, each pull at +24; uses in the whole key before them; deaths beside."""
import pickle,os,collections as C
for d,fs in (('mj',('ba','bb')),('nb',('ba','bb','bc'))):
  for f in sorted(os.listdir(d+'/p')):
    if f[:2] not in fs: continue
    P=pickle.load(open(f'{d}/p/{f}','rb')); m=P['mem']; hits=[]
    for e in P['ev']:
        if e[2:4]==('damage','taken') and e[4]['spell']==1235125 and (not hits or e[0]-hits[-1]>20): hits.append(e[0])
    if not hits: continue
    print('==',d,f[:2]); a,b=hits[0]-60,hits[-1]+10
    for g,s in m.items():
        R=[(round(e[0]),e[3],e[4]['category'],e[4].get('why') or '%.0f%%'%e[4].get('hp',-1)) for e in P['ev'] if e[1]==g and e[2]=='consumable' and e[4]['category'] in('healthstone','heal_potion')]
        print('  ',s,'| used whole key',[(t,c[:6],w) for t,k,c,w in R if k=='used'],'| in the pulls',dict(C.Counter((c,w) for t,k,c,w in R if k=='none' and a<t<b)))
