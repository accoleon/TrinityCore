"""standing.py ARCHIVE.sqlite [SUFFIX_RE]: our Nalorakk fights. By specialization and ability (Overwhelming Onslaught 1297793, Echoing Maul 1242887, Spectral
Slash 1255577): how many member-hits had a defensive, an external or a group cooldown standing, the lowest health in the seconds of the hit, and
the deaths; then the Demoralizing Screams 1262253 of each fight."""
import collections as C, json, re, sqlite3, statistics as S, sys
OWN = {108271: 'Astral Shift', 381755: 'Earth Elemental', 31224: 'Cloak of Shadows', 5277: 'Evasion', 1966: 'Feint', 118038: 'Die by the Sword', 23920: 'Spell Reflection',
       498: 'Divine Protection', 642: 'Divine Shield', 48707: 'Anti-Magic Shell', 48792: 'Icebound Fortitude', 55233: 'Vampiric Blood', 49039: 'Lichborne', 81256: 'Dancing Rune Weapon'}
EXT = {6940: 'Blessing of Sacrifice', 1022: 'Blessing of Protection', 204018: 'Blessing of Spellwarding'}
GRP = {97463: 'Rallying Cry', 31821: 'Aura Mastery', 145629: 'Anti-Magic Zone', 1307578: 'Soulcoil Barrier'}
SPEC = {250: 'Blood', 65: 'Holy', 71: 'Arms', 262: 'Elemental', 261: 'Subtlety'}
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); want = re.compile(sys.argv[2] if len(sys.argv) > 2 else '.')
T = C.defaultdict(list); D = []; F = []
for enc, inst, run, a, b, result in db.execute('select id,instance_id,run_id,opened_ms,ended_ms,result from encounter where encounter_id=3209').fetchall():
    mem = {g: (n, s) for g, n, s in db.execute('select guid,name,spec from encounter_player where encounter=?', (enc,))}
    lab = next(iter(mem.values()))[0][-3:]
    if not want.search(lab): continue
    am = [t for t, in db.execute("select t from event_row where instance_id=? and run_id=? and t between ? and ? and type='cast_verified' and json_extract(payload,'$.spell')=31821", (inst, run, a, b))]
    dead = db.execute('select guid,t_ms,spell from encounter_death where encounter=?', (enc,)).fetchall()
    scream = sorted({t // 300 for t, in db.execute('select t from damage_taken where instance_id=? and run_id=? and spell=1262253 and t between ? and ?', (inst, run, a, b))})
    held = [round((t - a) / 1000) for t, p in db.execute("select t,payload from event_row where instance_id=? and run_id=? and feature='avoid' and t between ? and ? and payload like '%block_plan%'", (inst, run, a, b))
            if 'first held' in p and json.loads(p)['prepared'] == 0 and json.loads(p)['runners'] > 0]
    F.append((lab, result, (b - a) / 1000, len(dead), [round(x * .3 - a / 1000) for x in scream], len(held)))
    D += [(lab, SPEC.get(mem[g][1]), round((t - a) / 1000, 1), s) for g, t, s in dead]
    for g, (n, s) in mem.items():
        up = {}; iv = C.defaultdict(list)
        for t, sp, w, d in db.execute('select t,spell,what,duration_ms from member_aura where guid=? and run_id=? and t between ? and ? order by t', (g, run, a - 30000, b)):
            if w == 2: iv[sp].append((up.pop(sp, a - 30000), t))
            elif w == 0: up[sp] = t
        for sp, t in up.items(): iv[sp].append((t, b))
        for t in am: iv[31821].append((t, t + 8000))
        for spell, gap in ((1297793, 5000), (1242887, 1500), (1255577, 13000)):
            grp = []
            for t, hr, ab, hp, mx in db.execute('select t,health_removed,absorbed,hp,max_hp from damage_taken where guid=? and run_id=? and spell=? and t between ? and ? order by t', (g, run, spell, a, b)):
                if grp and t - grp[-1][-1][0] < gap: grp[-1].append((t, hr, ab, hp, mx))
                else: grp.append([(t, hr, ab, hp, mx)])
            for h in grp:
                on = [sum(any(x <= q[0] + 5 and q[0] <= y + 5 for x, y in iv[sp]) for q in h) / len(h) for sp in ()]
                cov = lambda L: any(any(x < h[-1][0] and h[0][0] <= y for x, y in iv[sp]) for sp in L)
                low = min(100 * q[3] / q[4] for q in h)
                T[spell, SPEC.get(s)].append((cov(OWN), cov(EXT), cov(GRP), low, 100 * sum(q[1] for q in h) / h[0][4], any(dg == g and h[0][0] <= dt <= h[-1][0] + 1000 for dg, dt, _ in dead)))
NAME = {1297793: 'Overwhelming Onslaught', 1242887: 'Echoing Maul', 1255577: 'Spectral Slash'}
print(f"{'ability':24}{'specialization':15}{'hits':>5}{'own':>6}{'ext':>5}{'group':>6}{'none':>6}  lowest health, median / worst: with, none   loss % median with, none   deaths with, none")
for (sp, s), v in sorted(T.items(), key=lambda x: (str(x[0]))):
    n = [x for x in v if not (x[0] or x[1] or x[2])]; w = [x for x in v if x[0] or x[1] or x[2]]
    f = lambda q, i: f'{S.median(x[i] for x in q):.0f}' if q else '-'; m = lambda q: f'{min(x[3] for x in q):.0f}' if q else '-'
    print(f'{NAME[sp]:24}{str(s):15}{len(v):5}{sum(x[0] for x in v):6}{sum(x[1] for x in v):5}{sum(x[2] for x in v):6}{len(n):6}  {f(w,3)}/{m(w)}, {f(n,3)}/{m(n)}   {f(w,4)}, {f(n,4)}   {sum(x[5] for x in w)}, {sum(x[5] for x in n)}')
print('\nfights: party, result, seconds, deaths, seconds of screams, charge plans of a running Echo with the tank held'); [print(' ', *x) for x in sorted(F)]
print('median kill', S.median(x[2] for x in F if x[1] == 'kill') if any(x[1] == 'kill' for x in F) else '-'); print('deaths', *D, sep='\n  ')
