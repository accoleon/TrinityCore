"""refgathers.py: the reference's gathers (first-contact clusters): the gap before, creatures, Spirits, Matriarchs, Yearlings, the party's damage and loss a second in 20 s from the stand, and the casts by kind."""
from refmat import *
S = {108280:'HTT',98008:'SLT',97462:'Rally',114052:'Ascend',2825:'Bloodlust'}; B = {102543:'Incarnation',106951:'Berserk',107574:'Avatar',446035:'Bladestorm',13750:'AdrenalineRush',51690:'KillingSpree',227847:'Bladestorm'}
TK = {115203:'FortBrew',132578:'Niuzao',115399:'BlackOx',1241059:'CelInf',119582:'Purify'}; CC = {119381:'LegSweep',46968:'Shockwave',192058:'Capacitor',5246:'IntimShout',99:'IncapRoar',115078:'Paralysis',5938:'Shiv',2908:'Soothe'}; KICK = {116705,106839,6552,1766,57994}
OWN = {108271:'AstralShift',22812:'Barkskin',118038:'DieByTheSword',5277:'Evasion',31224:'Cloak',1966:'Feint',22842:'FrenziedRegen',61336:'SurvInst',185311:'CrimsonVial'}
def mpc_name(act, r, e): return next((v.get('name') for v in act.values() if v.get('gameID') == e), e)
if __name__ == '__main__':
    r = ref('26582959'); act, ab = r.master(); pl = r.players(); own = r.owner(); spec = {g: i['spec'].split('-')[-1] for g, i in pl.items()}; END = 1646; gid = lambda a: act.get(a, {}).get('gameID')
    casts = [(r.fs(e['timestamp']), spec[e['sourceID']], e['abilityGameID']) for e in r.events('Casts', 'Friendlies', 0, END) if e['type'] == 'cast' and e.get('sourceID') in pl]
    dt = [(r.fs(e['timestamp']), e) for e in r.events('DamageTaken', 'Friendlies', 0, END) if e['type'] == 'damage' and e.get('targetID') in pl]
    dd = []
    for e in mpc.ref_damage_events(r, 0, END):
        g = e.get('sourceID'); g = g if g in pl else own.get(g)
        if e['type'] == 'damage' and g in pl and e.get('targetID') not in pl and act.get(e.get('targetID'), {}).get('type') != 'Player': dd.append((r.fs(e['timestamp']), spec[g], (e['targetID'], e.get('targetInstance') or 0), e.get('amount', 0) + e.get('absorbed', 0)))
    dd.sort(key=lambda x: x[0]); T = sorted([x[0] for x in dd] + [x[0] for x in dt]); fights = []; a = b = T[0]
    for t in T[1:]:
        if t - b > 5: fights.append((a, b)); a = t
        b = t
    fights.append((a, b)); prev = 0
    hpmax = {}
    for t, e in dt:
        if e.get('maxHitPoints'): hpmax[e['targetID']] = e['maxHitPoints']
    print('fights', [(round(a), round(b)) for a, b in fights if b - a > 3])
    print('gaps over 5 s', [round(y[0] - x[1]) for x, y in zip(fights, fights[1:])], 'sum', round(sum(y[0] - x[1] for x, y in zip(fights, fights[1:]))))
    for i, g in enumerate(mpc.ref_gathers(r, 5)):
        st = g['stand']; fc = g['contact']
        nx = next((b for a, b in fights if a <= st <= b), st + 60); cr = {}
        for t, w, u, am in dd:
            if fc - .5 <= t <= st + 40: cr.setdefault(gid(u[0]), set()).add(u)
        c = C.Counter({k: len(v) for k, v in cr.items()}); d20 = sum(x[3] for x in dd if st <= x[0] < st + 20) / 20 / 1e6; last = max([b for a, b in fights if b < fc] or [0])
        loss = lambda tank, n: sum(e.get('amount', 0) + e.get('overkill', 0) for t, e in dt if st <= t < st + n and (e['targetID'] in pl and (pl[e['targetID']]['role'] == 'tank') == tank)) / n / 1e3
        k = lambda D, lo, hi: ' '.join(f'{D[s]}@{t-st:.0f}' for t, w, s in casts if s in D and st + lo <= t <= st + hi)
        ks = sum(s in KICK for t, w, s in casts if st <= t <= st + 40)
        print(f"\n#{i+1} first contact {fc:.0f} stand {st:.0f}; fighting since {next((round(a) for a, b in fights if a <= fc + 1 <= b + 2), '-')}, last gap ended a fight at {last:.0f}; creatures {sum(c.values())}: {({mpc_name(act, r, e): n for e, n in c.items()})}")
        print(f"   party {d20:.2f} M/s, tank loses {loss(True, 20):.0f}k/s, others {loss(False, 20):.0f}k/s in 20 s; kicks in 40 s {ks}"); print('   group:', k(S, -15, 60)); print('   burst:', k(B, -10, 40)); print('   tank :', k({x: y for x, y in TK.items() if x in (115203, 132578, 115399, 1241059)}, -5, 45)); print('   own  :', k(OWN, -5, 45)); print('   stops:', k(CC, -10, 45))
