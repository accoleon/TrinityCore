import pickle,sys,collections as C,json
s,k,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); st=float(sys.argv[5]) if len(sys.argv)>5 else 3
O=pickle.load(open('slim.pkl','rb')); o=O[s,k]; mem=o['mem']; G=o['G']; R=['Blood','Holy','Arms','Elemental','Subtlety']; T=next(g for g in mem if mem[g]=='Blood')
P=pickle.load(open(f'{s}/{k}.pkl','rb'))
for t,g,y,d,x,z in o['pull']:
    if a-5<=t<=b and y=='capacity' and d.get('result') in('decide','none_beside','outcome'):
        if d['result']=='decide': print(f"{t:.1f} DECIDE chosen {d['chosen']} beside {d['beside']} pulls {d['route_pulls']} chance {d['proj_death_chance']:.3f}/{d['max_death_chance']:.2f} kill {d['proj_kill_s']:.0f} draw {d['proj_draw_s']:.0f} members {d['members']} inflow {d['proj_inflow']/1e3:.0f}k dmg {d['proj_damage']/1e3:.0f}k d1 {d['d1']/1e3:.0f}k need {d['heal_need']/1e3:.0f}k heal {d['party_heal']/1e3:.0f}k reach {d['tank_reach']:.3f}/{d['other_reach']:.3f} burst {d['burst_ready']:.1f} group {d['group_ready']} lust {d['lust']} cand {d['candidates']} refused {d['refused'][:200]} patrols {d['patrols']}")
        else: print(f"{t:.1f}",json.dumps(d)[:420])
print('  t   alive tank  heal arms elem subt | tank raw k/s lost k/s | others lost k/s | party dmg k/s')
hp={m:1. for m in R}; alive={m:True for m in R}; t=a
ev=sorted([(x[0],'h',mem[x[1]],x[8]/x[9]) for x in o['taken'] if x[8] is not None and x[9]]+[(tt,'d' if y=='died' else 'r',mem.get(g),0) for tt,g,y,d in o['death'] if y in('died','revived') and g in mem]+[(e[0],'h',mem[g2],e[4]['target_hp_pct']/100) for e in P['ev'] if e[2]=='heal' and e[3]=='done' and e[4].get('target_hp_pct') is not None for g2 in mem if e[4].get('target_guid','').endswith('%08X'%g2)])
i=0
while t<b:
    while i<len(ev) and ev[i][0]<t+st:
        _,y,m,v=ev[i]; i+=1
        if y=='h': hp[m]=v
        elif y=='d': alive[m]=False
        else: alive[m]=True; hp[m]=.6
    al=C.Counter(o['ent'].get(g) for g,(x,z) in G.items() if x<=t+st and z>t)
    tk=[x for x in o['taken'] if t<=x[0]<t+st]; raw=sum(x[6]+x[7] for x in tk if x[1]==T)/st/1e3; lost=sum(x[5] for x in tk if x[1]==T)/st/1e3; ol=sum(x[5] for x in tk if x[1]!=T)/st/1e3
    dm=sum(x[3] for x in o['ddone'] if t<=x[0]<t+st)/st/1e3
    print(f"{t:6.0f} {sum(al.values()):3} "+' '.join('%4.0f'%(hp[m]*100) if alive[m] else ' xxx' for m in R)+f" | {raw:5.0f} {lost:5.0f} | {ol:5.0f} | {dm:6.0f} "+' '.join(f"{e}x{n}" for e,n in al.most_common()))
    t+=st
print('spells on the others and the tank:')
c=C.Counter()
for x in o['taken']:
    if a<=x[0]<=b: c['T' if x[1]==T else mem[x[1]][:1]+'',x[3],x[4]]+=x[5]
for q,v in c.most_common(22): print('  ',q,round(v/1e3),'k')
D={'defensive','external','group_cooldown'}
for e in P['ev']:
    if a<=e[0]<=b and ((e[2]=='timeline' and e[3] in D) or (e[2]=='cooldown' and e[3]=='cast') or (e[2]=='death' and e[3] in('died','revived')) or (e[2]=='rotation' and e[3]=='interrupt_outcome') or (e[2]=='pull' and e[3] in('pull','chain','next','overlap','kill_order'))):
        d=e[4]
        if e[2]=='pull': print(f"{e[0]:.1f} pull {e[3]}",json.dumps(d)[:330])
        elif e[2]=='rotation': print(f"{e[0]:.1f} kick {mem.get(e[1])} {d.get('spell')} {d.get('result') or d.get('outcome')} {d.get('caster_entry') or d.get('caster')}")
        else: print(f"{e[0]:.1f} {e[3]} {mem.get(e[1])}",d.get('spell'),d.get('spell_name',''),d.get('target',''),d.get('killer_name',''),d.get('hp_before',''),d.get('hp_pct',''))
