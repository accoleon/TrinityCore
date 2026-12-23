import pickle,sys,collections as C
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
ROLE={'Kedrel':'TANK','Braev':'HEAL','Gelvein':'ARMS','Gouglor':'ELE','Tethou':'SUB'}
def sh(n): return next((v for k,v in ROLE.items() if n.startswith(k)),n)
n=0
for x in P:
    nm={g:sh(a) for g,a,_ in x['pl']}; o=x['o']
    dead=[(t,g) for t,g,f,ty,d,_,_ in x['ev'] if f=='death' and ty=='died' and t<=x['e']+15000]
    for td,g in dead:
        if td<o: continue
        n+=1
        print(f"\n##### {n} {x['suf']} enc{x['id']} t={(td-o)/1000:.1f} {nm[g]} dies  (pull {(x['e']-o)/1000:.0f}s {x['r']}); others dead: "+str([ (round((a-o)/1000),nm[b]) for a,b in dead if a<td]))
        for t,gg,f,ty,d,px,py in x['ev']:
            if not td-13000<=t<=td+100: continue
            r=(t-td)/1000
            if gg==g and f=='damage' and ty=='taken' and (d['health_removed'] or d['absorbed']):
                print(f"{r:6.1f} HIT {d['spell']} {d['kind'][:3]} orig {d['original']/1e3:.0f}k dmg {d['damage']/1e3:.0f}k rem {100*d['health_removed']/d['max_hp']:.0f}% abs {100*d['absorbed']/d['max_hp']:.0f}% mult {d['damage_mult']:.2f} -> hp {100*d['hp']/d['max_hp']:.0f}%{' KILL' if d['killed'] else ''}")
            elif f=='heal' and ty=='done' and d.get('target_guid','').endswith('%08X'%g) and d['effective']/d['target_max_hp']>.03:
                print(f"{r:6.1f}    heal {nm.get(gg,gg)} {d['spell']} {100*d['effective']/d['target_max_hp']:.0f}% (over {100*d['overheal']/d['target_max_hp']:.0f})")
            elif f=='rotation' and ty=='cast_verified' and (gg==g or nm.get(gg)=='HEAL'):
                print(f"{r:6.1f}  * {nm[gg]} casts {d['spell']} -> {sh(d['target'])}")
            elif gg==g and f=='controller' and ty=='defensive_hit': print(f"{r:6.1f}  D {d['driver_spell']} proj {d['projected_pct']:.0f} own {d['own_standing']} cov {d['covered']} none '{d['none_why']}' {d['order_state']} {d['spell']}")
            elif f=='consumable' and gg==g: print(f"{r:6.1f}  C {ty} {d.get('category')} {d.get('name','')} {d.get('why','')}")
            elif f=='heal' and ty=='projection' and d['member_guid']==g: print(f"{r:6.1f}      proj now {d['now_pct']:.0f} -> {d['projected_pct']:.0f} loss {d['loss_pct']:.0f} due {d['due_pct']:.0f} rand {d['random_hit_pct']:.0f} cast {d['cast_pct']:.0f} per {d['periodic_pct']:.0f} rate {d['rate_loss_pct']:.0f} la {d['look_ahead_ms']} scale {d['hits_scale']:.2f}")
            elif f in('timeline',) and ty in('group_cooldown',): print(f"{r:6.1f}  G {nm.get(gg)} {d['spell_name']}")
            elif f=='controller' and ty=='external_wait' and sh(d['target'])==nm[g]: print(f"{r:6.1f}  W external {d['why']} {d['driver_spell']} proj {d['projected_pct']:.0f} in {d['cross_in_ms']}")
