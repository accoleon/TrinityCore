import pickle
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in D:
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    r=[(round(e[0]),e[4].get('why')) for e in P['ev'] if e[3]=='leftover' and 'boss' in str(e[4].get('why'))]
    b=[e[0] for e in P['ev'] if e[2]=='damage' and e[4].get('target_entry')==246404]
    st=[round(e[0]) for e in P['ev'] if e[2]=='pull' and e[3]=='carry' and e[4].get('result')=='gather' and e[4].get('boss')==246404]
    ga=[round(e[0]) for e in P['ev'] if e[2]=='pull' and e[3]=='chain' and e[4].get('result')=='gathered']
    out=[]
    for t,w in r:
        if out and out[-1][2]==w and t-out[-1][1]<8: out[-1][1]=t
        else: out.append([t,t,w])
    print(s,k,'Nal',b and round(b[0]),'carry gather',st,'gathered',[g for g in ga if b and b[0]-120<g<b[0]],[o for o in out if 'door' in o[2]])
