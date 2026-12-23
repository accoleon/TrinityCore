import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
for P in mj.load('/tmp/qw/qr/p',['bb','bc','bd']):
    mem=P['mem']; ev=P['ev']
    G=[e for e in ev if e[4].get('what')=='guard_issued']
    for g in G:
        t=g[0]; cast=next(e for e in ev if e[3]=='cast' and e[2]=='cooldown' and e[4].get('spell')==51052 and e[0]>=t)
        print('=====',P['s'],round(t,1),'cast',round(cast[0],1),'delay',round(cast[0]-t,2), 'tank at',round(cast[5],1),round(cast[6],1))
        for m in mem:
            row=[]; 
            for e in ev:
                if e[1]==m and t-2<=e[0]<=t+8:
                    d=e[4]
                    if e[3]=='aura' and d.get('spell')==145629: row.append(f"{e[0]-t:+.1f} ZONE {d['what']}")
                    elif e[2]=='damage' and e[3]=='taken' and (d.get('spell') in(1234734,)or d.get('health_removed',0)>.1*d['max_hp']): row.append(f"{e[0]-t:+.1f} hit {d['spell']} {round(100*d['hp']/d['max_hp'])}%")
                    elif e[2] in('position','movement','walk','hazard','ground','encounter','reposition','stand') or e[3] in ('walk','hazard','position','move','reposition','step','stand'):
                        row.append(f"{e[0]-t:+.1f} {e[2]}.{e[3]} "+' '.join(f"{k}={v}" for k,v in d.items() if k in('why','reason','spell','kind','entry','result','what','walk_yd','to_x','to_y','from','hazard','hazard_spell','role','state','x','y','end','yd'))[:170])
            pos=[(round(e[0]-t,1),round(e[5],1),round(e[6],1)) for e in ev if e[1]==m and t-1<=e[0]<=t+7 and e[5] is not None]
            pp=[]; 
            for p in pos:
                if not pp or p[0]-pp[-1][0]>=1: pp.append(p)
            print(' --',mem[m],pp); 
            for r in row: print('      ',r)
