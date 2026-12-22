"""refmat.py [REF]: the reference's Matriarchs: Mother's Wrath stacks by time, its swings on the tank with the stacks they had, Yearling and Matriarch deaths, the tank's and the party's cooldowns round them."""
import sys, collections as C, importlib.machinery, importlib.util
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight'); sys.path.insert(0, str(ROOT / 'tools/lib'))
l = importlib.machinery.SourceFileLoader('mpc', str(ROOT / 'tools/mplus-compare/mplus-compare')); s = importlib.util.spec_from_loader('mpc', l); mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
def ref(sel): return mpc.resolve_ref(sel, mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs'))
if __name__ == '__main__':
    r = ref(sys.argv[1] if len(sys.argv) > 1 else '26582959'); act, ab = r.master(); pl = r.players(); T = next(g for g, i in pl.items() if i['role'] == 'tank')
    gid = lambda a: act.get(a, {}).get('gameID'); k = lambda e, w: (e.get(w + 'ID'), e.get(w + 'Instance') or 0); END = 1646
    ev = []; st = C.defaultdict(int); H = []
    for e in r.events('Deaths', 'Enemies', 0, END):
        if e['type'] == 'death' and gid(e['targetID']) in (241808, 241809): ev.append((r.fs(e['timestamp']), 'dead', gid(e['targetID']), k(e, 'target')))
    for a, b in ((0, 400), (909, 1146), (1414, END)):
        for e in r.events('Buffs', 'Enemies', a, b):
            if e.get('abilityGameID') == 1238053: ev.append((r.fs(e['timestamp']), e['type'], e.get('stack') or 1, k(e, 'target')))
    sw = []
    for e in r.events('DamageTaken', 'Friendlies', 0, END):
        if e['type'] == 'damage' and gid(e.get('sourceID')) == 241808: sw.append((r.fs(e['timestamp']), 'swing', e, k(e, 'source')))
    print(sorted({(x[0] // 1, x[2]) for x in ev if x[1] == 'dead'}))
    out = []
    for t, w, x, u in sorted(ev + sw, key=lambda x: x[0]):
        if w == 'swing':
            out.append((st[u], x.get('unmitigatedAmount', 0))); print(f"{t:7.1f} swing {u} stacks {st[u]} {act.get(x['targetID'],{}).get('name','?') if x['targetID']!=T else 'TANK'} hitType {x.get('hitType')} raw {x.get('unmitigatedAmount',0)/1e3:.0f} amount {x.get('amount',0)/1e3:.0f} absorbed {x.get('absorbed',0)/1e3:.0f}")
        elif w == 'dead': print(f'{t:7.1f} {"Matriarch" if x == 241808 else "Yearling"} {u} dead')
        else: st[u] = 0 if w == 'removebuff' else x; print(f'{t:7.1f} {w} {x} {u}')
    by = C.defaultdict(list)
    for a, b in out:
        if b: by[a].append(b)
    print({a: (len(v), round(mpc.med(v) / 1e3)) for a, v in sorted(by.items())})
