# Members' arrival at the second gather's stand after the tank's: arrive.py <pickle> [seconds after the key's start to read]
import pickle,sys,math,collections as C,statistics as S
names,rows=pickle.load(open(sys.argv[1],'rb'));sfx=lambda g:names[g][-2:]
K={};stand=C.defaultdict(list);pos=C.defaultdict(list)
for t,g,k,x,y,z,d in rows:
    if g not in names:continue
    s=sfx(g)
    if k=='run.keystone' and d.get('result')=='running':K.setdefault(s,t)
    if x:pos[g].append((t,x,y))
    if k=='pull.stand_pack' and d.get('stand') and names[g].startswith('Viadok') and s in K and t>K[s]:
        if not stand[s] or stand[s][-1][1]!=d['chain']:stand[s].append((t,d['chain'],d['tank_x'],d['tank_y'],d['fighting']))
allv=[]
for s in sorted(K):
    L=stand[s]
    # the second stand: the first one more than 60 yd from the first
    two=next((q for q in L if math.hypot(q[2]-L[0][2],q[3]-L[0][3])>60),None) if L else None
    if not two:print(s,'no second stand; stands',[(round((q[0]-K[s])/1000),round(q[2]),round(q[3])) for q in L]);continue
    t,_,X,Y,n=two;o=[]
    for g,nm in names.items():
        if nm[-2:]!=s or nm.startswith('Viadok') or not pos[g]:continue
        a=next((q[0] for q in pos[g] if t-10000<=q[0]<=t+60000 and math.hypot(q[1]-X,q[2]-Y)<=20),None)
        o.append((nm[:-2],None if a is None else round((a-t)/1000,1)))
    allv+=[v for _,v in o if v is not None]
    print(s,'stand at %d s (%.0f,%.0f) fighting %d'%((t-K[s])/1000,X,Y,n),*('%s %s'%q for q in o))
if allv:print('members',len(allv),'median %.1f worst %.1f'%(S.median(allv),max(allv)),'later than 3 s:',sum(v>3 for v in allv))
