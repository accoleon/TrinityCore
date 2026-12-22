import tl,json
for s,p in sorted(tl.P.items()):
    b=p["boss"] or 3000
    R=[]
    for r in tl.rows(s,60,b+3,"feature='pull' and type='carry'"):
        d=json.loads(r[7]); x=d["result"]
        if x in("boss_opening","boss_waits","gather","boss_pull","boss_pull_failed","too_heavy","boss_ready","boss_done","boss_hold_bound"): R.append(f"{r[0]:.0f} {x}"+(f"(alive {d.get('carried_alive')}, {d.get('boss_yd',0):.0f} yd, {d.get('seconds',0):.0f}s)" if 'failed' in x else f"({d.get('load_share')})" if 'heavy' in x else ""))
    print(s,"boss",round(b),"; ".join(R))
