import sys,pickle,collections as C
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
if '-d' in sys.argv: i=sys.argv.index('-d');D=sys.argv[i+1];del sys.argv[i:i+2]
k,a,b,st=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]);P=pickle.load(open(f'{D}/{k}.pkl','rb'));L={}
for e in P['ev']:
    if e[0]<a-20: continue
    if e[0]>b: break
    if e[1] in P['mem'] and e[5] is not None: L[int((e[0]-a)//st),P['mem'][e[1]][:4]]=(e[5],e[6])
for i in range(int((b-a)//st)): print(round(a+i*st),*[f"{m}:{L[i,m][0]:.0f},{L[i,m][1]:.0f}" if (i,m) in L else m+':-' for m in('Bloo','Holy','Arms','Elem','Subt')])
