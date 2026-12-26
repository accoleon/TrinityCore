import pickle
D=pickle.load(open('logs.pkl','rb')); d=D['24460440']
print('boss',d['boss'])
for a in(53563,156910):
    for g in d['pl']:
        L=d['A'].get((g,a),[]); print(a,d['pl'][g]['spec'],[(round(t),k) for t,k,s in L][:14])
