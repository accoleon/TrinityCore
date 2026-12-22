import pickle,sys
K=pickle.load(open('/tmp/gn/ours.pkl','rb')); k=K[int(sys.argv[1])]; a,b=float(sys.argv[2]),float(sys.argv[3]); spec=sys.argv[4]
nm={163201:'EXE',12294:'MS',7384:'OP',845:'CLV',227847:'BSTORM',167105:'CS',107574:'AVA',260708:'SWEEP',1464:'SLAM',22568:'FB',441591:'RAV',285381:'PW',213764:'SWI',1822:'RAKE',5221:'SHRED',5217:'TF',102543:'INC',1243807:'FF',274837:'FF'}
g=next(x for x,s in k['members'].items() if s==spec); R=k['rows']; out=[]
for f in('rotation.cast_verified','rotation.cast_unverified','rotation.cast_refused','cooldown.cast','target.threat_hold','death.died','rotation.interrupt'):
    for t,x,d in R.get(f,[]):
        if x==g and a<=t<=b:
            sp=int(d.get('spell') or 0)
            out.append((t,{'rotation.cast_verified':'','rotation.cast_unverified':'~','rotation.cast_refused':'REFUSED ','cooldown.cast':'cd '}.get(f,f+' ')+(nm.get(sp,str(sp)) if sp else d.get('what','')),d.get('target_entry') or '',d.get('power_before',d.get('power_now','')),d.get('power_max','') if 'refused' in f else ''))
p=a
for o in sorted(out,key=lambda o:o[0]): print('%.1f (+%.1f) %s'%(o[0],o[0]-p,' '.join(map(str,o[1:])))); p=o[0]
