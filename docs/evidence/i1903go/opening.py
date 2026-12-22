import tl,json
# at each carry gather: what the gate still lacked, the puller's chosen spawn, errands and uses until the end, members in combat
for s,p in sorted(tl.P.items()):
    b=p["boss"] or 3000; pick=None; used=set(); g=None
    for r in tl.rows(s,60,b+3,"feature in ('gate') or (feature='pull' and type='carry')"):
        d=json.loads(r[7])
        if r[3]+"."+r[4]=="gate.pick": pick=(round(r[0]),d["spawn"])
        if r[4]=="use" and d["result"]=="used": 
            used.add(d["spawn"])
            if pick and pick[1]==d["spawn"]: pick=None
            if g: print("   ",round(r[0]),"used",d["spawn"],r[1][:4],"errand" if d["errand"] else "puller")
        if r[4]=="errand" and g: print("   ",round(r[0]),"errand",d["spawn"],r[1][:4],round(d["yd"]),"yd; wanted",d["gathers_left"],d["spends_left"])
        if r[4]=="carry" and d["result"]=="gather" and not (r[0]>b-12): 
            g=r[0]; urn=[x for x in used if 12190010<=x<=12190015]; print(s,round(g),"carry gather; gathered",len(used)-len(urn),"urns",len(urn),"puller's chosen spawn",pick)
        if r[4]=="carry" and "failed" in d["result"]: print("   ",round(r[0]),"boss_pull_failed; urns",len([x for x in used if 12190010<=x<=12190015]),"gathered",len([x for x in used if x<12000000])); g=None
