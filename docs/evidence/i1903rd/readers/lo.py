import pickle,sys
d,k,a,b=sys.argv[1:5];a=float(a);b=float(b)
P=pickle.load(open(f"s_{d}_{k}.pkl","rb"));out=[]
for t,g,f,y,p,x,z in P['ev']:
    if not a<=t<=b: continue
    r=p.get('result')
    if f=='pull' and y=='leftover':
        if r=='refused': s=f"{p['why'].replace('4294967295','BOSS')}" + (f"[n{p['creatures']} k{p.get('proj_kill_s',0):.0f} c{p.get('chance',-1):.2f} yd{p.get('beside_yd',0):.0f}]" if p.get('chance',-1)>=0 or p.get('beside_yd') else '')
        elif r=='too_heavy': s=f"TOO_HEAVY sum={p['summoner']} c{p['chance']:.2f} n{p['creatures']}"
        elif r in('overlap','walk_on'): s=f"{r.upper()} rp{p['route_pull']} n{p['creatures']} c{p.get('chance',-1):.2f} beside{p['beside']}@{p['beside_yd']:.0f} death{p.get('death_s',-1):.0f}".replace('4294967295','BOSS')
        elif r=='not_asked': s=f"na:{p['why']}"
        else: s=f"{r}({p.get('held_by','')})"
    elif f=='pull' and y=='pull': s=f"<<{r} {p.get('picker','')} {p.get('name','')} yd{p.get('target_yd',0):.0f}>>"
    elif f=='pull' and y=='chain' and r in('begin','stand','gathered','goes_on','tank_health','skip'): s=f"[{r} {p.get('kind','')}{p.get('why','')} a{p.get('alive','')}]"
    elif f=='pull' and y=='move_refused' : s=f"mv_ref:{p.get('why') or p.get('gate') or p.get('reason')}"
    elif f=='death' and y=='died': s=f"!!DIED {P['mem'].get(g)}"
    elif f=='shelter' : s=f"sh.{y}:{p.get('phase') or p.get('result') or p.get('why') or ''}"
    elif f=='pull' and y in('jail_wait','far','far_pull','walk_hold','patrol','healer_hold','stay_for_prison') or f=='walk_hold': s=f"{y}:{p.get('result') or p.get('why')}"
    else: continue
    if not out or out[-1][1]!=s: out.append((t,s))
print(d,k,' | '.join(f"{t-a if len(sys.argv)>5 else t:.0f} {s}" for t,s in out))
