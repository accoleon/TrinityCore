import pickle,sys,collections as C
d=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl','rb'))[24460440]
N={121253:'KS',205523:'BoK',100780:'TP',115181:'BoF',1241059:'CI',119582:'pb',115203:'FORT',116705:'kick',322109:'ToD',132578:'NIU',322101:'EH',115399:'box',325153:'EK',109132:'roll',116841:'TL',115546:'taunt',119381:'sweep',116847:'RJW',123986:'CB',115078:'para',322729:'SCK'}
a,b=float(sys.argv[1]),float(sys.argv[2])
x=[(t,s,h,m) for t,g,s,ty,_,_,h,m,_ in d['casts'] if g==821 and ty=='cast' and a<=t<=b]
L=[];last=None
for t,s,h,m in x:
    n=N.get(s) or '%s/%s'%(s,d['ab'].get(s))
    L.append((t,n,h,m))
print(' '.join('%.1f:%s'%(t,n) for t,n,_,_ in L))
cnt=C.Counter(n for _,n,_,_ in L); print({k:(v,round(v*60/(b-a),1)) for k,v in cnt.most_common()})
g=[t for t,n,_,_ in L if n in('KS','BoK','TP','BoF','CI','NIU','EH','EK','RJW','CB','ToD','SCK','FORT')]
print('gaps over 2 s',[(round(p,1),round(q-p,1)) for p,q in zip(g,g[1:]) if q-p>2])
print('hp',[(round(t),round(100*h/m)) for t,n,h,m in L if h and m][::4])
