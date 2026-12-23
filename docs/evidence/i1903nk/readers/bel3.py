"""bel3.py: the Paladin's defensive_hit rows (the lane's need per predicted hit) of The Hoardmonger at +24, and the source line of its Divine Protection casts."""
import pickle,os
for d,fs in (('mj',('ba','bb')),('nb',('ba','bb','bc'))):
  for f in sorted(os.listdir(d+'/p')):
    if f[:2] not in fs: continue
    P=pickle.load(open(f'{d}/p/{f}','rb')); h=next(k for k,v in P['mem'].items() if v=='Holy'); print('==',d,f[:2])
    hits=[]
    for e in P['ev']:
        if e[2:4]==('damage','taken') and e[4]['spell']==1235125 and (not hits or e[0]-hits[-1]>20): hits.append(e[0])
    if not hits: continue
    for e in P['ev']:
        if e[1]==h and hits[0]-60<e[0]<hits[-1]+8:
            if e[2:4]==('controller','defensive_hit') and min(abs(e[0]-t) for t in hits)<6: print('  %.0f'%e[0],{k:v for k,v in e[4].items() if k not in('party','member','name','kind')})
            if e[2] in('rotation','timeline') and e[4].get('spell') in(498,642) : print('  %.0f'%e[0],e[2],e[3],{k:v for k,v in e[4].items() if k!='target'})
            if e[2:4]==('heal','cast') and e[4].get('spell')==633 or (e[2:4]==('rotation','cast_verified') and e[4]['spell'] in(633,1022)): print('  %.0f'%e[0],'FORB',e[4])
