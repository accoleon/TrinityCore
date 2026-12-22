"""Which reach on the straight way to a gather matches the recorded approach costs of i1903dd run 5 (keys: cost recorded, way within the reach).
usage: PYTHONPATH=../i1903eg python3 replay_reach.py DB"""
import sys,math,json,sqlite3,collections
import os; DB=sys.argv[1]
src=open('replay.py').read().rsplit('main()',1)[0]; exec(src)
c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True); P=parties(c,5)
spawns=[l.rstrip('\n').split('\t') for l in open('../i1903d/spawns-2825.tsv')][1:]
hostile={r[0] for r in c.execute("select distinct json_extract(payload,'$.entry') from event where run_id=5 and feature='pull' and type='kill'")}
for R in (28,25,23,20):
  C=collections.Counter(); ex=[]
  for sfx in P:
    r=classify(c,5,sfx,P[sfx]); kills=[(t,p.get('spawn_id')) for t,_,f,ty,_,_,p in r['rows'] if ty=='kill']
    for t,_,f,ty,x,y,p in r['rows']:
      if f=='gate' and ty=='pick' and p['spawn'] in GATHER and t>200:
        k={s for u,s in kills if u<=t}; th=[s for s in spawns if int(s[1]) in hostile and int(s[0]) not in k and '8' in s[6].split(',') and int(s[1])!=241812]
        hit=[s for s in th if seg((x,y),GATHER[p['spawn']][:2],(float(s[3]),float(s[4])))<=R]
        C[(p['cost']>0,len(hit)>0)]+=1
        if p['cost']==0 and hit and len(ex)<12: ex.append((sfx,p['spawn'],p['threats'],len(th),[(s[0],s[2],s[7]) for s in hit][:5]))
  print(R,dict(C))
