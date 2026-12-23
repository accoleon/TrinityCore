import sys
sys.path.insert(0,'/tmp/qw/x/r'); import mj
# every leave for a pull in the calm: margin left at the decision, and the wind each member then takes in the next wind
WIND={1252825,1253043,1252826,1257562}
names={}
for d in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{d}/p'):
    ev=P['ev']; mem=P['mem']; tk=[g for g in mem if mem[g]=='Blood'][0]
    for e in ev:
        x=e[4]
        if e[2]=='damage' and 'Harsh Wind' in str(x.get('name','')) : names[x.get('spell')]=names.get(x.get('spell'),0)+1
    for e in ev:
        if e[2]=='shelter' and e[3]=='leave' and e[1]==tk and e[4].get('kind')=='pull' and e[4]['result']=='leave' and e[4].get('phase')=='calm':
            x=e[4]; m=x['ms_until_wind']-x['needed_ms']
            if m>9000: continue
            w=e[0]+x['ms_until_wind']/1000
            t={}
            for f in ev:
                if w-1<=f[0]<=w+12 and f[2]=='damage' and f[3]=='taken' and f[1] in mem and f[4].get('spell') in WIND:
                    t.setdefault(mem[f[1]][:4],[]).append(round(f[0]-w,1))
            dead=[(mem[f[1]][:4],round(f[0]-w,1)) for f in ev if f[1] in mem and w<=f[0]<=w+12 and f[3] in('died','death')]
            print(d,P['s'],P['lv'],round(e[0],1),x['why'],'margin',m,'yd',round(x['path_yd']),x.get('name'),'wind ticks',{k:(len(v),v[0],v[-1]) for k,v in t.items()},'dead',dead)
print(names)
