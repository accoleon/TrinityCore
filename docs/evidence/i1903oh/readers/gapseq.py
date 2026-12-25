from d import *; from check import allcasts
N={121253:'KS',205523:'BoK',100780:'TP',115181:'BoF',1241059:'CI',119582:'pb',115203:'FORT',116705:'kick',322101:'EH',119381:'sweep',132578:'NIU',123986:'CB',115546:'taunt',115078:'para',322109:'ToD',116841:'TL'}
for name,a,b in [('ab',86,100),('ai',43,57),('aa',39,53),('ac',38,52),('aa',61,66),('aa',71,77),('aa',86,91),('ai',76,80),('ai',87,92),('ai',94,99),('ag',99,106)]:
    k=[k for k in keys() if k['name']==name][0]; T=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
    print('==',name,a,b,' '.join('%.1f:%s'%(t,N.get(s,s)) for t,s in allcasts(k,T,a,b)))
    for e in ev(k,['cast','tank_relief','out_of_melee','order','interrupt','cast_refused'],a,b,T):
        p=e[5]
        if e[3]=='cast' and p.get('what') in('not_cast','filler'): print('   %.1f'%e[0],p.get('what'),p.get('gate',''),p.get('spell'),p.get('target',''),{q:p[q] for q in('keg_charges','keg_recharge_ms','keg_recovery_ms','power') if q in p})
        elif e[3]=='tank_relief': print('   %.1f'%e[0],'relief',p['answer'],round(p['now_pct']))
        elif e[3]=='out_of_melee' and p.get('what')!='summary': print('   %.1f'%e[0],'melee',p['what'])
        elif e[3]=='cast_refused': print('   %.1f'%e[0],'core refused',p.get('spell'),p.get('result'),p.get('power_now'))
        elif e[3]=='order' and p['kind'] not in('kick',) and p['state'] in('issued','fired'): print('   %.1f'%e[0],'order',p['kind'],p['state'],p.get('spell'),p.get('need',''))
    pw=[(round(e[0]-(e[5].get('read_ms') or 0)/1000,1),N.get(e[5]['spell'],e[5]['spell']),e[5].get('power_before')) for e in ev(k,['cast_verified','cast_unverified'],a,b,T)]
    print('   power',pw)
