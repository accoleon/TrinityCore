import pickle,sys
D=sys.argv[1]
import collections
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));m=P['mem']
    dead={};out=[];hold=collections.defaultdict(list)
    for e in P['ev']:
        p=e[4]
        if e[3]=='battle_res_hold': hold[p['target']].append((round(e[0],1),p['reason'],p.get('charges'),round(p.get('fight_left_s',-1))))
        if e[2]=='death' or (e[2]=='rotation' and e[3]=='died'): pass
    print(k); 
    for n,h in hold.items():
        g=[]
        for x in h:
            if g and x[0]-g[-1][-1][0]<60: g[-1].append(x)
            else: g.append([x])
        for x in g:
            if any(y[1]=='range' for y in x): print('   ',n,x)
