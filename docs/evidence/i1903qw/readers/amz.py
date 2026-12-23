import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
for P in mj.load('/tmp/qw/qr/p'):
    mem=P['mem']; ev=P['ev']; enc=[(x[0][:6],round(x[1]),round(x[2] or 0)) for x in P['enc']]
    print('==',P['s'],P['lv'],enc)
    tank=[g for g in mem if mj.role(mem[g])=='tank'][0]
    for e in ev:
        d=e[4]
        if e[2]=='metrics' and False: pass
        if d.get('spell')==51052 and e[3] in('cast',) and 'what' not in d:
            near=[x for x in ev if e[0]-1.5<=x[0]<=e[0]+.1 and x[3] in('order','cooldown_plan','group_cooldown','claimed') and x[4].get('spell')==51052]
            aur=[x for x in ev if e[0]-.1<=x[0]<=e[0]+7 and x[3]=='aura' and x[4].get('spell')==145629 and x[4]['what']=='apply']
            dmg=C.Counter()
            for x in ev:
                if x[2]=='damage' and x[3]=='taken' and e[0]<=x[0]<=e[0]+6: dmg[mem.get(x[1],'?')[:4]]+=x[4].get('health_removed',0)+x[4].get('absorbed',0)
            i=[ (x[3],x[4].get('state'),x[4].get('what'),x[4].get('kind'),x[4].get('window'),x[4].get('driver'),x[4].get('why')) for x in near if x[4].get('state') in('issued',None)]
            print(f"  {e[0]:.1f} {mem.get(e[1])} at {round(e[5]) if e[5] else 0},{round(e[6]) if e[6] else 0} inside {sorted({mem[x[1]][:4] for x in aur if x[1] in mem})} {i}")
