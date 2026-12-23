from plib import *
for P in Q:
    r=[(round(e[0]),round(e[4]['party_heal_peak']/1e3),round(e[4]['party_heal_limit']/1e3),round(e[4]['party_heal']/1e3)) for e in P['ev'] if e[2]=='pull' and e[3]=='capacity' and e[4].get('result')=='learn']
    print(P['s'],P['lv'],'max peak',max(x[1] for x in r),'limits',[x[2] for x in r if x[2]>0],'capacity over time',[x[3] for x in r])
