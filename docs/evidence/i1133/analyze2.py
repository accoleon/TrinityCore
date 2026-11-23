"""Item 1133: analyze.py <window.sqlite> [max first-entry offset ms: the staged parties] -- walk_clear pack vs linked, engaged follow-ups, attackers per pull window, wipes.
Groups = the finder groups with an enter row on map 33. Pull windows = pulling row to the group's next pulling row."""
import os, sqlite3, sys, json, statistics as st, collections
MAP = os.environ.get('MAP','33'); BOSS = os.environ.get('BOSS','Lord Godfrey')
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
med = lambda x: st.median(x) if x else None
G = [r[0] for r in c.execute("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and map=" + MAP + " group by 1 having min(t) <= (select min(t) from event where feature='run' and type='enter' and map=" + MAP + ") + OFFSET order by min(t)".replace('OFFSET', sys.argv[2] if len(sys.argv) > 2 else '10000000000')) if c.execute("select count(*) from event where feature='pull' and type='pull' and json_extract(payload,'$.group')=?", (r[0],)).fetchone()[0] > 0]  # the finder groups that ran (a group of four that disbanded has no pull row)
allp, alln, allat, allw, allfollow = [], [], [], [], [0, 0]
for g in G:
    mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'$.group')=? and guid is not null", (g,))]
    q = ','.join(map(str, mem))
    rows = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where feature='pull' and type='pull' and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='pulling' order by t", (g,))]
    kills = [t for (t,) in c.execute("select t from event where feature='pull' and type='kill' and json_extract(payload,'$.group')=? and json_extract(payload,'$.name')='" + BOSS + "'", (g,))]
    wc = [(i, t, d) for i, (t, d) in enumerate(rows) if d.get('picker') == 'walk_clear']
    packs = [d['pack'] for _, _, d in wc]
    lk = [d.get('linked') for _, _, d in wc if d.get('linked') is not None]
    lp = [d.get('linked_puller_pool') for _, _, d in wc if d.get('linked_puller_pool') is not None]
    p1 = [(i, t, d) for i, t, d in wc if d['pack'] == 1]
    fol = sum(1 for i, t, d in p1 if i + 1 < len(rows) and rows[i + 1][1]['picker'] == 'engaged' and rows[i + 1][1]['pack'] >= 2)
    allfollow[0] += fol; allfollow[1] += len(p1)
    att = []
    for i, (t, d) in enumerate(rows):
        te = rows[i + 1][0] if i + 1 < len(rows) else (kills[0] if kills else t + 60000)
        a = c.execute(f"select max(json_extract(payload,'$.attackers')) from event where feature='spacing' and type='posture' and guid in ({q}) and json_extract(payload,'$.what')='melee' and t>=? and t<?", (t, te)).fetchone()[0]
        if a is not None: att.append(a)
    deaths = [t for (t,) in c.execute(f"select t from event where guid in ({q}) and feature='death' and type='died' and map=" + MAP + " order by t")]
    wipes = 0; i = 0
    while i < len(deaths):
        j = i
        while j + 1 < len(deaths) and deaths[j + 1] - deaths[i] <= 30000: j += 1
        if j - i + 1 >= 3: wipes += 1; i = j + 1
        else: i += 1
    print(f"{g}: boss_kill={'yes' if kills else 'no'} pulls={len(rows)} walk_clear={len(wc)} pack median {med(packs)} linked median {med(lk)} linked_puller_pool median {med(lp)} | pack1 {len(p1)} followed-by-engaged(pack>=2) {fol} | attackers median {med(att)} (windows {len(att)}) | deaths {len(deaths)} wipes {wipes}")
    allp += packs; alln += lk; allat += att; allw.append(wipes)
    for i, t, d in wc:
        if d['pack'] == 1 and d.get('linked_puller_pool') is not None and not d['pack'] < d['linked_puller_pool']:
            print(f"   pack1 pull NOT pack<linked_puller_pool: pull_n {d['pull_n']} {d['name']} pack {d['pack']} linked {d.get('linked')} linked_puller_pool {d['linked_puller_pool']}")
print(f"POOLED walk_clear pulls {len(allp)} pack median {med(allp)} linked median {med(alln)} | pack-1 pulls {allfollow[1]} followed by engaged pack>=2: {allfollow[0]} | attackers median {med(allat)} worst {max(allat) if allat else None} | wipes {sum(allw)}")
for r in c.execute("select json_extract(payload,'$.group'), t, payload from event where feature='wipe' or type='wipe'"): print('wipe event', r)
