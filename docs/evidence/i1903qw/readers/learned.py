import sys,re,statistics as st
sys.path.insert(0,'/tmp/qw/x/r'); import mj
for P in mj.load('/tmp/qw/qr/p'):
    mem=P['mem']; ev=P['ev']
    for x in P['enc']:
        if x[0]!='The Hoardmonger': continue
        a,b=x[1],x[2]; out=[]
        for e in ev:
            d=e[4]
            if a<=e[0]<=b and e[3]=='entry' and d.get('spell')==1234734 and d.get('targets'):
                h=dict((m[1][:5],int(m[2])//1000) for m in re.finditer(r'(\w+) share [\d.]+ impact_ms -?\d+ hit (\d+)',d['targets']))
                o={mem[y[1]][:4]:y[4]['original']//1000 for y in ev if abs(y[0]-e[0]-d['land_ms']/1000-.2)<.8 and y[2]=='damage' and y[3]=='taken' and y[4].get('spell')==1234734}
                out.append((round(e[0]-a,1),d['state'],h,'actual before reductions',o))
        print(P['s'],P['lv']); 
        for o in out[:60]: print('   ',*o)
