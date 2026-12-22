"""Every enemy cast with a cast bar of the stored Den of Nalorakk runs: outcome, who stopped it, with what, how late, what the
completed one dealt. Writes ref_casts.json beside the caller's working directory (argument 1)."""
import importlib.machinery, importlib.util, json, sys
from collections import defaultdict, Counter
from pathlib import Path
sys.dont_write_bytecode = True
R = '/home/accoleon/wowmidnight'
sys.path.insert(0, R + '/tools/lib')
l = importlib.machinery.SourceFileLoader('mc', R + '/tools/mplus-compare/mplus-compare')
s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)

# Cast names that stop a cast without an interrupt effect (a stun, incapacitate, fear, knock, grip).
STOPS = {119381: 'Leg Sweep', 115078: 'Paralysis', 116844: 'Ring of Peace', 99: 'Incapacitating Roar', 5211: 'Mighty Bash',
         102793: "Ursol's Vortex", 132469: 'Typhoon', 22570: 'Maim', 5246: 'Intimidating Shout', 107570: 'Storm Bolt', 46968: 'Shockwave',
         192058: 'Capacitor Totem', 51490: 'Thunderstorm', 197214: 'Sundering', 51514: 'Hex', 853: 'Hammer of Justice', 115750: 'Blinding Light',
         221562: 'Asphyxiate', 207167: 'Blinding Sleet', 49576: 'Death Grip', 108199: "Gorefiend's Grasp", 179057: 'Chaos Nova',
         202137: 'Sigil of Silence', 207684: 'Sigil of Misery', 202138: 'Sigil of Chains', 217832: 'Imprison', 8122: 'Psychic Scream',
         64044: 'Psychic Horror', 88625: 'Chastise', 5484: 'Howl of Terror', 6789: 'Mortal Coil', 30283: 'Shadowfury', 2094: 'Blind',
         408: 'Kidney Shot', 1776: 'Gouge', 1833: 'Cheap Shot', 31661: "Dragon's Breath", 157981: 'Blast Wave', 157980: 'Supernova',
         113724: 'Ring of Frost', 118: 'Polymorph', 19577: 'Intimidation', 109248: 'Binding Shot', 187650: 'Freezing Trap', 186387: 'Bursting Shot',
         236776: 'High Explosive Trap', 357214: 'Wing Buffet', 368970: 'Tail Swipe', 372048: 'Oppressing Roar', 360806: 'Sleep Walk',
         384110: 'Wrecking Throw', 5782: 'Fear', 211881: 'Fel Eruption', 20066: 'Repentance', 255654: 'Bull Rush', 20549: 'War Stomp',
         107079: 'Quaking Palm', 324312: 'Clash', 198898: 'Song of Chi-Ji', 385952: 'Shield Charge', 325153: 'Exploding Keg', 1122: 'Infernal'}

def run(ref, rec, out):
    act, ab = ref.master()
    pl = ref.players(); own = ref.owner()
    ev = lambda *a: ref.events(*a, check=False)
    casts = [e for e in ev('Casts', 'Enemies') if act.get(e.get('sourceID'), {}).get('gameID')]
    ints = ev('Interrupts', 'Friendlies')
    pc = [e for e in ev('Casts', 'Friendlies') if e['type'] == 'cast' and (e.get('sourceID') in pl or e.get('sourceID') in own)]
    dth = defaultdict(list)
    for e in ev('Deaths', 'Enemies'):
        dth[(e.get('targetID'), e.get('targetInstance') or 0)].append(e['timestamp'])
    if not (casts and ints):
        return None
    hits = [e for e in ev('DamageTaken', 'Friendlies') if e.get('sourceID') in act and e['type'] == 'damage']
    byab = defaultdict(list)
    for e in hits:
        byab[(e.get('sourceID'), e.get('sourceInstance') or 0)].append(e)
    seen = defaultdict(set)
    try:
        dd = ref.events('DamageDone', 'Friendlies', check=False) or ref.events('DamageTaken', 'Enemies', check=False)
    except Exception:
        dd = []
    for e in dd:
        if act.get(e.get('targetID'), {}).get('type') != 'Player':
            seen[int(ref.fs(e['timestamp']))].add((e.get('targetID'), e.get('targetInstance') or 0))
    last = {}; open_ = {}; rows = []
    evs = sorted([(e['timestamp'], 0, e) for e in casts] + [(e['timestamp'], 1, e) for e in ints if e['type'] == 'interrupt'], key=lambda x: (x[0], x[1]))
    def close(k, t, how, **kw):
        o = open_.pop(k, None)
        if o:
            o.update(end=ref.fs(t) if t else None, how=how, **kw); rows.append(o)
    lens = defaultdict(list)
    for t, kind, e in evs:
        if kind == 0:
            k = (e['sourceID'], e.get('sourceInstance') or 0)
            if e['type'] == 'begincast':
                close(k, None, 'stopped')
                ts = ref.fs(t)
                open_[k] = dict(t=ts, unit=list(k), entry=act[k[0]]['gameID'], npc=act[k[0]].get('name'), spell=e['abilityGameID'], name=ab.get(e['abilityGameID']),
                                targets=len(seen[int(ts)] | seen[int(ts) - 1] | seen[int(ts) + 1]), duration=e.get('duration'))
            elif e['type'] == 'cast' and k in open_ and open_[k]['spell'] == e['abilityGameID']:
                b = open_[k]['t']; lens[e['abilityGameID']].append(ref.fs(t) - b); close(k, t, 'completed')
        else:
            k = (e['targetID'], e.get('targetInstance') or 0)
            if k in open_ and open_[k]['spell'] == e.get('extraAbilityGameID'):
                src = e['sourceID']; src = own.get(src, src)
                close(k, t, 'interrupted', by=pl.get(src, {}).get('spec'), with_=e.get('abilityGameID'), with_name=ab.get(e.get('abilityGameID')))
    for k in list(open_):
        close(k, None, 'stopped')
    ln = {s: mc.med(v) for s, v in lens.items()}
    for o in rows:
        L = ln.get(o['spell']) or 3.0
        o['cast_s'] = ln.get(o['spell'])
        if o['how'] == 'stopped':
            k = tuple(o['unit']); b = o['t']
            d = [x for x in dth.get(k, []) if b - .1 <= ref.fs(x) <= b + L + .3]
            cc = [(ref.fs(e['timestamp']), e) for e in pc if e['abilityGameID'] in STOPS and b - .6 <= ref.fs(e['timestamp']) <= b + L]
            if d:
                o['how'] = 'died'; o['end'] = ref.fs(d[0])
            elif cc:
                tgt = [c for c in cc if (c[1].get('targetID'), c[1].get('targetInstance') or 0) == k] or cc
                o.update(end=tgt[-1][0], with_=tgt[-1][1]['abilityGameID'], with_name=STOPS[tgt[-1][1]['abilityGameID']], by=pl.get(tgt[-1][1]['sourceID'], {}).get('spec'))
            elif not dth and not hits:
                pass
        if o['how'] == 'completed':
            k = tuple(o['unit'])
            h = [e for e in byab[k] if ab.get(e.get('abilityGameID')) == o['name'] and 0 <= ref.fs(e['timestamp']) - o['end'] <= 8]
            o['dmg'] = sum(e.get('unmitigatedAmount') or e.get('amount', 0) for e in h); o['net'] = sum(e.get('amount', 0) + e.get('absorbed', 0) for e in h)
        out.append(dict(o, run=rec['id'], level=rec['level']))
    return rows

if __name__ == '__main__':
    c = mc.WclCache(mc.runtime_root() / 'cache' / 'warcraftlogs'); out = []; info = {}
    for p in sorted(mc.MPLUS_STORE.glob('*/*.json')):
        rec = json.loads(p.read_text()); rid = p.stem
        lv = rec.get('level') or rec.get('mythic_level') or (rec.get('run') or {}).get('mythic_level')
        try:
            r = mc.resolve_ref(rid, c); rows = run(r, dict(id=rid, level=lv), out)
            info[rid] = dict(level=lv, specs=[v['spec'] for v in r.players().values()], casts=len(rows or []), end=round((r.end_ms - r.start_ms) / 1000))
        except mc.Fail as f:
            info[rid] = str(f)[:90]
        print(rid, info[rid], file=sys.stderr)
    json.dump(dict(rows=out, info=info), open(sys.argv[1], 'w'))
