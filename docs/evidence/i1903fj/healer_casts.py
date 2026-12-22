import pickle,json,collections,sys,numpy as np; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fj/tree/docs/evidence/i1903ev')
import hoardlib as h
K=next(k for k in json.load(open('kills.json')) if k['run']==26582959); r=np.load('ref.npz'); O=pickle.load(open('ours.pkl','rb')); con,_=h.connect('/tmp/i1903dp/dj.sqlite:8,9'); P={p['id']:p for p in h.pulls(con,[8,9])}
NM={5394:'HST',1267068:'Stormstream Totem',444995:'Surging Totem',108287:'Totemic Projection',98008:'Spirit Link Totem',61295:'Riptide',1064:'Chain Heal',77472:'Healing Wave',73685:'Unleash Life',378081:'NS'}
BEL=[9.5,51.7,96.5,136.7,176.8,216.8]
name=lambda a: NM.get(a,K['abilities'].get(str(a),str(a)))
def tally(items):
  for lab,f in (('4 s before a bellow',0),('a member missing 45% or more',1),('any',2)):
    c=collections.Counter(); S=0; free=0; prelow=[]
    for hp,bel,casts in items:
      N=len(hp); T=np.arange(N)/10; pre=np.zeros(N,bool)
      for b in bel: pre|=(T>=b-4)&(T<b)
      m=[pre,(1-hp).max(1)>=.45,np.ones(N,bool)][f]; S+=m.sum()/10; last=0
      for t,s in casts:
        if 0<=t<N/10 and m[int(t*10)]: c[name(s)]+=1
    print('  ',lab,f'{S:.0f} s:',', '.join(f'{k} {v/S*60:.1f}' for k,v in c.most_common(12)),'| all a minute',round(sum(c.values())/S*60,1))
rid=[i for i,s in K['players'].items() if 'Resto' in s][0]
rc=[(e['t'],e['abilityGameID']) for e in K['pcasts'] if str(e['sourceID'])==rid and e['type']=='cast']
print('REF'); tally([(r['hp'],BEL,rc)])
it=[]; mv=collections.Counter(); kinds=collections.Counter()
for q,z in O:
  p=P[q['id']]; g=[a for a,s in p['members'].items() if s=='Resto'][0]
  cs=[]; 
  for t,sub,f,ty,pl in con.execute("select t,subsystem,feature,type,payload from event where guid=? and t between ? and ? and subsystem='Combat' and (feature='rotation' or feature='cast')",(g,p['start'],p['start']+z['N']*100)):
    kinds[f+'.'+ty]+=1; d=json.loads(pl)
    if ty in ('cast_verified','cast_unverified') and d.get('why')!='cancelled_by_core': cs.append(((t-p['start'])/1e3,d.get('spell')))
  it.append((z['hp'],z['bel'],cs))
  XY=con.execute("select t,x,y from event where guid=? and t between ? and ? order by t",(g,p['start'],p['start']+z['N']*100)).fetchall()
  sec={}
  for t,x,y in XY: sec[int((t-p['start'])/500)]=(x,y)
  for a in sec:
    if a+1 in sec and a*5<z['N']:
      d=((sec[a][0]-sec[a+1][0])**2+(sec[a][1]-sec[a+1][1])**2)**.5; low=(1-z['hp'][min(a*5,z['N']-1)]).max()>=.45; mv[(low,d>1)]+=1
print('OURS'); tally(it); print(kinds.most_common(12)); print('half seconds (a member low, healer moving):',mv)
pr=[r['hp'][int(b*10)-1].tolist() for b in BEL]; po=[z['hp'][int(b*10)-2].tolist() for _,z in O for b in z['bel'][1:] if b>20]
for l,v in (('ref',pr),('ours, second bellow on',po)):
  v=np.array(v).flatten(); print('members at a bellow',l,len(v),'at 95%+',(v>=.95).mean().round(2),'under 80%',(v<.8).mean().round(2))
