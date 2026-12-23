import pickle,sys
s,k,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
P=pickle.load(open({'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}[s]+f'/{k}.pkl','rb'))
l=-9
for e in P['ev']:
    if e[3]=='stand_pack' and a<=e[0]<=b and e[0]-l>1.5: l=e[0]; print(round(e[0],1),(round(e[4]['tank_x'],1),round(e[4]['tank_y'],1)),e[4]['units'],'FAR',e[4]['far'])
