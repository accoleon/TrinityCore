import sqlite3, json, sys, collections
for path in sys.argv[1:]:
    db = sqlite3.connect(path)
    rows = db.execute("select t, guid, type, payload from event where subsystem='Group' and feature in ('pull','run') and type in ('enter','end','pull','kill','patrol_wait','move_refused','hold_spot') order by t").fetchall()
    g = collections.defaultdict(list)
    for t, guid, ty, p in rows:
        p = json.loads(p); g[p.get('group')].append((t, ty, p))
    print('==', path.split('/')[-1])
    tot = collections.Counter()
    for grp, ev in sorted(g.items()):
        enter = next((t for t, ty, p in ev if ty == 'enter'), None)
        end = next((p for t, ty, p in ev if ty == 'end'), None)
        if enter is None: continue
        pulls = [(t, p) for t, ty, p in ev if ty == 'pull' and p.get('result') == 'pulling']
        kills = [t for t, ty, p in ev if ty == 'kill']
        # fight time = pull -> last kill before next pull; gap = last kill -> next pull
        fight = gap = 0
        for i, (t, p) in enumerate(pulls):
            nxt = pulls[i+1][0] if i+1 < len(pulls) else (kills[-1] if kills else t)
            ks = [k for k in kills if t <= k <= nxt]
            if ks: fight += ks[-1]-t; gap += nxt-ks[-1]
            else: gap += nxt - t
        pw = sum(p.get('waited_ms', 0) or 0 for t, ty, p in ev if ty == 'patrol_wait' and p.get('result') != 'begin')
        ref = sum(p.get('refused', 0) for t, ty, p in ev if ty == 'move_refused' and p.get('kind') == 'chase')
        rel = sum(1 for t, ty, p in ev if ty == 'hold_spot' and p.get('result') == 'released')
        first = pulls[0][0] if pulls else enter
        secs = end['seconds'] if end else None
        print(f"{grp[-2:]} secs={secs} pulls={len(pulls)} to_first_pull={(first-enter)/1e3:.0f} fight={fight/1e3:.0f} gap={gap/1e3:.0f} patrol_wait_ms_field={pw/1e3:.0f} chase_ref={ref} released={rel}")
