import pickle,sys
D=sys.argv[1]
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));last=-99
    out=[];rides=[]
    for e in P['ev']:
        if e[2]=='shelter' and e[3]=='leave':
            p=e[4]
            if e[0]-last>8: out.append((round(e[0]),p['result'],p['kind'],p['why'],round(p['path_yd']),p['ms_until_wind']//1000,p['needed_ms']//1000,f"{p['from']}>{p['to']}"))
            last=e[0]
        if e[2]=='pace' and e[3]=='ride' and e[4].get('case')and e[0]>800 : rides.append((round(e[0]),e[4]['result']))
    print(k,[o for o in out]);print('  rides',sorted(set(rides))[:12])
