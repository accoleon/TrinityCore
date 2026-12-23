import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev=P['ev'];mem=P['mem']
    D=[e for e in ev if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry')==250478]
    eng=[round(e[0]) for e in ev if e[2]=='pull' and e[3]=='engaged' and e[4].get('entry')==250478]
    ki=[round(e[0]) for e in ev if e[2]=='pull' and e[3]=='kill' and e[4].get('entry')==250478]
    sent=[(round(x[1]),x[2] and round(x[2]),x[3]) for x in P['enc'] if x[0]=='Sentinel of Winter']
    if not D: print(S,P['s'],'no damage',eng,ki,sent);continue
    a=D[0][0];b=D[-1][0]; tot=sum(e[4]['amount'] for e in D)
    oth=C.Counter();
    for e in ev:
        if a<=e[0]<=b and e[2]=='damage' and e[3]=='done' and e[4].get('target_entry') and e[4]['target_entry']!=250478: oth[e[4]['target']]+=e[4]['amount']
    g=C.Counter(int((e[0]-a)//20) for e in D); w=C.Counter()
    for e in D: w[int((e[0]-a)//20)]+=e[4]['amount']
    m=C.Counter()
    for e in D: m[mem.get(e[1],'?')[:4]]+=e[4]['amount']
    print(S,P['s'],P['lv'],'engaged',eng,'killed',ki,'Sentinel',sent,'struck',round(a),round(b),f'{b-a:.0f}s dmg {tot/1e6:.0f}M',dict((k,round(v/1e6)) for k,v in m.items()),'others',{k:round(v/1e6) for k,v in oth.most_common(6)})
    print('     per 20 s M',[round(w[i]/1e6,1) for i in range(max(w)+1)])
