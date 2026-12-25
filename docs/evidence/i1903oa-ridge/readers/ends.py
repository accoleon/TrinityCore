# logs: each member's own casts from a tomb wave's landing until 9 s later, and whether the member's tomb (nearest at landing) was killed
import pickle,collections as C
E='/home/accoleon/wowmidnight-runtime/evidence/'
K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb')); A=pickle.load(open(E+'i1903np-ridge/work/avatar.pkl','rb')); refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}
for run,k in K.items():
    r=refs[run]
    for w in sorted(t for ev in A[run].values() for t,ty,s in ev if s==1241463 and ty=='cast'):
        tb=[v['ev'] for v in r['U'].values() if v['name']=='Glacial Tomb' and v['ev'] and w-1<v['ev'][0][0]<w+12]
        print(run,round(w),'tombs struck',len(tb),'of 5; ended alive',[ (round(e[-1][0]-w,1),round(100*(e[-1][2] or 0)/930000)) for e in tb if (min([x[2] for x in e if x[2] is not None] or [1]))>0])
        for g,(s,_) in k['pl'].items():
            c=[(round(x[0]-w,1),k['ab'].get(x[2],x[2])) for x in k['casts'] if x[1]==g and x[3]=='cast' and x[2]!=1 and 0<=x[0]-w<9]
            f=[x for x in c if x[1] in('Blessing of Freedom',"Tiger's Lust",'Divine Shield','Bladestorm','Avatar','Ravager','Shimmer','Blink','Ice Block','Ice Cold','Cloak of Shadows','Vanish','Shadowstep','Spirit Walk','Wind Rush Totem','Gust of Wind','Fade','Bear Form','Cat Form','Travel Form','Stampeding Roar','Wild Charge',"Death's Advance",'Wraith Walk','Shadowmeld','Escape Artist','Heroic Leap','Charge','Roll','Divine Steed','Dash','Sprint','Feral Lunge','Ghost Wolf')]
            if f: print('     ',s,f)
