import pickle,sys
from collections import defaultdict
D=sys.argv[1]
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));o=defaultdict(float);n=defaultdict(int);big=[]
    for e in P['ev']:
        if e[2]=='controller' and e[3]=='order' and e[4].get('step')=='hold' and e[4].get('state') in('landed','expired','cancelled'):
            d=e[4].get('detail');a=e[4].get('age_ms',0)/1000;o[d]+=a;n[d]+=1
            if a>8: big.append((round(e[0]-a),round(a,1),d,e[4]['state']))
    print(k,{d:(n[d],round(o[d])) for d in o},big)
