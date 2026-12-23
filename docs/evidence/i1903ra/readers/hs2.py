import pickle,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in D:
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    g=next(a for a,b in P['mem'].items() if b[:4]=='Holy')
    r=[e for e in P['ev'] if e[1]==g and e[4].get('what')in('heal_stand','heal_stand_end') and e[2]=='spacing']
    runs=[];cur=[]
    for e in r+[None]:
        if e and cur and e[0]-cur[-1][0]<2: cur.append(e);continue
        if len(cur)>=8: runs.append((round(cur[0][0]),round(cur[-1][0]-cur[0][0],1),len(cur),cur[0][4]['target'],round(cur[0][4]['distance'],1),round(cur[-1][4]['distance'],1)))
        cur=[e]
    tot=sum(b for a,b,*_ in runs)
    print(s,k,len(r),'flicker s',round(tot,1),runs[:7])
