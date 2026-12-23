import pickle,collections as C
for d in('qz','qr'):
  for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(f"s_{d}_{k}.pkl","rb")); 
    r=[(round(e[0]),P['mem'].get(e[1],'-')[:4],e[4]['caller'],round(e[4]['d2']),round(e[4]['path_len']),e[4].get('points'),e[4].get('surface_added'),round(e[5]),round(e[6])) for e in P['ev'] if (e[2],e[3])==('steer','leg') and e[4].get('path_len',0)>2.2*e[4].get('d2',0)+15 and e[1]]
    print(d,k,len(r),[x for x in r if x[4]>x[3]*2.2+15][:14])
