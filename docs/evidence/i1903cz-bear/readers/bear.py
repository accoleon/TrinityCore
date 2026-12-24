#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""bear.py ARCHIVE[:RUN] MODE [LO HI]: the Guardian of each key beside its own log, on mplus-compare's readers.
MODE line: per 5 s the creatures in the fight, what they give the tank by bot_gather_incoming, what came after armor, the health lost, own and other
healing, the lowest health, Ironfur stacks. MODE check: the party damage by 100 s, the creatures that joined by 45 s and when they are dead, deaths and wipes,
Cat Form with creatures in the fight and what put the tank in it, the choice of the first gather. MODE casts: the second of each defensive. MODE kit: the ratios of bot_gather_tank over LO..HI."""
import sys, re, json, collections as C, importlib.util, statistics as S
from importlib.machinery import SourceFileLoader
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight')
sys.argv, ARGV = ['x'], sys.argv[1:]
sys.path.insert(0, str(ROOT/'tools/mplus-compare'))
ldr = SourceFileLoader('mc', str(ROOT/'tools/mplus-compare/mplus-compare'))
mc = importlib.util.module_from_spec(importlib.util.spec_from_loader('mc', ldr)); sys.modules['mc'] = mc; ldr.exec_module(mc)
LOGS = {'log-27217303': '27217303', 'log-26976463': '26976463', 'log-27263458': '27263458', 'log-27177711': '27177711'}
sql = (Path(__file__).resolve().parents[4]/'sql/updates/characters/bots/bots_2_data_bot_gather.sql').read_text()
ROW = {int(m[1]): float(m[2]) for m in re.finditer(r"^\((\d+), 24, '[^']*', ([\d.]+), [\d.]+, [\d.]+, [\d.]+, \d", sql, re.M)}
IRON = 192081
DEF = {192081: 'Ironfur', 22842: 'FrenziedReg', 22812: 'Barkskin', 61336: 'SurvInst', 102558: 'Incarnation', 1269658: 'WildGuardian', 204066: 'LunarBeam', 768: 'CatForm', 5487: 'BearForm', 1261868: 'HeartWild', 106839: 'SkullBash', 6807: 'Maul', 2908: 'Soothe'}
SELF_PETS = set()

def ref_side(rid, hi):
    r = mc.resolve_ref(rid, mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')); T = r.by_role('tank')[0]; actors, abil = r.master(); own = r.owner()
    # the key's clock: the fight's start
    life, hits, heals = {}, [], []
    def seen(a, i, t):
        e = actors.get(a, {})
        if e.get('type') == 'Player' or a in own or a in r.players(): return
        k = (a, i or 0); life.setdefault(k, [e.get('gameID'), t, None, t]); life[k][3] = t
    for e in r.events('DamageTaken', 'Friendlies', 0, hi):
        t = r.fs(e['timestamp'])
        if e['type'] != 'damage': continue
        seen(e.get('sourceID'), e.get('sourceInstance'), t)
        if e.get('targetID') == T and e.get('hitType') not in mc.AVOID_WCL:
            hits.append((t, actors.get(e.get('sourceID'), {}).get('gameID'), e.get('amount', 0)+e.get('absorbed', 0), e.get('amount', 0)+e.get('overkill', 0), e.get('hitPoints', 0), e.get('maxHitPoints', 0), e.get('unmitigatedAmount', 0), e.get('abilityGameID')))
    for e in mc.ref_damage_events(r, 0, hi):
        if e['type'] == 'damage': seen(e.get('targetID'), e.get('targetInstance'), r.fs(e['timestamp']))
    for e in r.events('Deaths', 'Enemies', 0, hi):
        k = (e.get('targetID'), e.get('targetInstance') or 0)
        if k in life: life[k][2] = r.fs(e['timestamp'])
    for e in r.events('Healing', 'Friendlies', 0, hi):
        if e.get('targetID') == T and e['type'] == 'heal':
            s = e.get('sourceID'); heals.append((r.fs(e['timestamp']), s == T or own.get(s) == T, e.get('amount', 0), e.get('amount', 0)+e.get('overheal', 0)))
    dmg = [(t, x[2]) for a, v in mc.ref_player_damage(r, 0, hi).items() for x in v for t in [x[0]]]
    st = [(r.fs(e['timestamp']), e['type'], e.get('stack')) for e in r.events('Buffs', 'Friendlies', 0, hi) if e.get('targetID') == T and e.get('abilityGameID') == IRON]
    n, iron = 0, []
    for t, ty, k in st:
        n = 1 if ty == 'applybuff' else 0 if ty == 'removebuff' else k if k is not None else n; iron.append((t, n))
    casts = [(t, s) for t, s, *_ in mc.ref_player_casts(r, 0, hi, 300).get(T, [])]
    names = {a: v.get('gameID') for a, v in actors.items()}
    aur = mc.ref_auras(r, 0, hi).get(T, {})
    return dict(life=[(v[0], v[1], v[2] if v[2] else v[3]) for v in life.values()], hits=hits, heals=heals, dmg=dmg, iron=iron, casts=casts, aur=aur, death=[r.fs(e['timestamp']) for e in r.events('Deaths','Friendlies',0,hi) if e.get('targetID')==T])

def our_side(P, hi):
    T = P.tank(); s = P.start; ms = lambda x: s+int(x*1000); o = P.db
    ent = dict(o.q('select id, entry from unit')); hits, heals = [], []
    for t, d in [(t, d) for t, g, d in o.rows([T], 'damage', 'taken', s, ms(hi), P.run)]:
        if d.get('outcome') in mc.AVOID_OURS: continue
        hits.append(((t-s)/1000, d.get('source_entry'), d.get('original') or 0, d.get('health_removed') or 0, d.get('hp') or 0, d.get('max_hp') or 0, 0, d.get('spell')))
    nm = P.name_of(T)
    for t, g, d in o.rows(list(P.members), 'heal', 'done', s, ms(hi), P.run):
        if d.get('target') == nm: heals.append(((t-s)/1000, g == T, d.get('effective') or 0, d.get('amount') or 0))
    life = [(ent.get(u), (a-s)/1000, ((b or ms(hi))-s)/1000) for u, a, b in o.q('select unit, begin_ms, end_ms from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?', P.run, P.instance, s, ms(hi))]
    dmg = [((t-s)/1000, d.get('amount') or 0) for t, g, d in o.rows(list(P.members), 'damage', 'done', s, ms(hi), P.run) if d.get('target_entry')]
    iron = [((t-s)/1000, 0 if w == 2 else st) for t, w, st in o.q('select t, what, stacks from member_aura where run_id=? and guid=? and spell=? and t between ? and ? order by id', P.run, T, IRON, s, ms(hi))]
    casts = [((t-s)/1000, sp) for t, sp, *_ in mc.dedupe_casts(mc.our_casts(P, T, s, ms(hi), ('rotation','heal','cooldown','kick','chain')))]
    aur = {k: [(t-s/1000, x) for t, x in v] for k, v in mc.our_auras(P, ms(hi)).get(T, {}).items()}
    return dict(life=life, hits=hits, heals=heals, dmg=dmg, iron=iron, casts=casts, aur=aur, death=[(t-s)/1000 for t in P.deaths.get(T, [])])

def rate(side, a, b):
    """over a..b: seconds, creature rows a second, after armor, lost, own (with overhealing), own effective, others effective, party damage"""
    n = b-a; rows = sum(ROW.get(e, 0)*max(0, min(b, y)-max(a, x)) for e, x, y in side['life'])/n; cr = sum(max(0, min(b, y)-max(a, x)) for e, x, y in side['life'])/n
    h = [x for x in side['hits'] if a <= x[0] < b]; q = [x for x in side['heals'] if a <= x[0] < b]
    return dict(cr=cr, rows=rows, raw=sum(x[2] for x in h)/n, lost=sum(x[3] for x in h)/n, ownr=sum(x[3] for x in q if x[1])/n, ownE=sum(x[2] for x in q if x[1])/n, oth=sum(x[2] for x in q if not x[1])/n,
                dmg=sum(x[1] for x in side['dmg'] if a <= x[0] < b)/n, low=min([100*x[4]/x[5] for x in h if x[5]] or [100]), mh=S.median([x[5] for x in side['hits'] if x[5]] or [0]))

def stacks(side, a, b):
    t0, n, area = a, 0, 0.
    for t, k in side['iron']:
        if t < a: n = k; continue
        if t >= b: break
        area += n*(t-t0); t0, n = t, k
    return (area+n*(b-t0))/(b-a)

def checks(P, side, hi):
    s = P.start; T = P.tank(); o = P.db
    print('  deaths', [(P.name_of(g), round((t-s)/1000)) for g, v in P.deaths.items() for t in v if s <= t <= s+hi*1000])
    for t, w in o.q('select t, what from member_aura where run_id=? and guid=? and spell=768 and t between ? and ? order by id', P.run, T, s, s+int(hi*1000)):
        if w == 2: continue
        at = (t-s)/1000; n = sum(1 for e, a, b in side['life'] if a <= at < b); near = [DEF.get(x, x) for c, x in side['casts'] if at-1 <= c <= at+.3]
        print(f"  Cat Form at {at:.1f} s, creatures in the fight {n}, casts around it {near}")
    for t, d in o.q("select t, payload from event_row where run_id=? and feature='pull' and type='capacity' and t between ? and ? and payload like ? order by t", P.run, s-20000, s+int(hi*1000), f'%"instance_id":{P.instance},%'):
        d = json.loads(d) if isinstance(d, str) else d
        if d.get('result') in ('decide', 'none_beside', 'outcome'):
            print(f"  {(t-s)/1000:.0f} s", {k: d[k] for k in ('result', 'outcome', 'reason', 'chain', 'chosen', 'ceiling', 'beside', 'proj_death_chance', 'proj_kill_s', 'proj_inflow', 'fight_s', 'inflow', 'forced', 'refused', 'members') if k in d and d[k] != ''})

def main():
    arch, mode = ARGV[0], ARGV[1]; lo, hi = (float(ARGV[2]), float(ARGV[3])) if len(ARGV) > 3 else (0., 130.)
    o = mc.Ours(arch); ps = o.parties(24); route = {i: r for i, r in o.q('select instance_id, route from keystone_run')}
    refs = {}
    for P in ps:
        rid = LOGS.get(route.get(P.instance))
        if not rid or P.members[P.tank()]['spec'] != 'Druid-Guardian': continue
        if rid not in refs: refs[rid] = ref_side(rid, hi)
        for name, side in (('log '+rid, refs[rid]), (f'key {P.instance}', our_side(P, hi))):
            if name.startswith('log') and refs[rid].get('shown'): continue
            if name.startswith('log'): refs[rid]['shown'] = True
            print(f"== {name}  tank deaths {[round(x) for x in side['death']]}")
            if mode == 'line':
                a = lo
                while a < hi:
                    r = rate(side, a, a+5); a += 5
                    print(f"  {a-5:5.0f} s creatures {r['cr']:4.1f} rows {r['rows']/1e3:5.0f}k after armor {r['raw']/1e3:4.0f}k lost {r['lost']/1e3:4.0f}k own {r['ownE']/1e3:4.0f}k others {r['oth']/1e3:4.0f}k low {r['low']:3.0f}% ironfur {stacks(side, a-5, a):.1f} party {r['dmg']/1e6:.1f}M")
            elif mode == 'check':
                first = [x for x in side['life'] if x[1] <= 45]
                print(f"  damage by 100 s {sum(x for t, x in side['dmg'] if t <= 100)/1e6:.0f}M; joined by 45 s {len(first)}, by second {sorted(round(x[1]) for x in first)}, dead at {max([x[2] for x in first] or [0]):.0f} s; lowest tank health {rate(side, 0, hi)['low']:.0f}%")
                if name.startswith('key'): checks(P, side, hi)
            elif mode == 'casts':
                by = C.defaultdict(list)
                for t, s in side['casts']:
                    if s in DEF and lo <= t <= hi and s != IRON: by[DEF[s]].append(round(t))
                print('  '+'; '.join(f"{k} {','.join(map(str, v))}" for k, v in sorted(by.items(), key=lambda x: x[1][0])), '| Ironfur casts', sum(1 for t, s in side['casts'] if s == IRON and lo <= t <= hi), f"mean stacks {stacks(side, lo, hi):.1f}")
            else:
                r = rate(side, lo, hi)
                print(f"  creatures {r['cr']:.1f} rows {r['rows']/1e3:.0f}k raw_share {r['raw']/max(1,r['rows']):.2f} reach {r['lost']/max(1,r['rows']):.2f} own/rows {r['ownr']/max(1,r['rows']):.2f} own/health {r['ownr']/max(1,r['mh']):.4f} own/party damage {r['ownr']/max(1,r['dmg']):.4f} others {r['oth']/1e3:.0f}k max health {r['mh']/1e6:.2f}M low {r['low']:.0f}%")

def fit():
    """Raw share, reach, own healing and spread of bot_gather_tank over 5 s bins of LO..HI with two creatures or more, logs and keys apart and by size."""
    arch=ARGV[0]; lo,hi=float(ARGV[2]),float(ARGV[3]); o=mc.Ours(arch); route={i:r for i,r in o.q('select instance_id, route from keystone_run')}; bins=[]
    for P in o.parties(24):
        rid=LOGS.get(route.get(P.instance))
        if not rid or P.members[P.tank()]['spec']!='Druid-Guardian': continue
        for kind,side in (('log',ref_side(rid,hi)),('key',our_side(P,hi))):
            end=min([hi]+[d for d in side['death']]); a=lo; mh=S.median([x[5] for x in side['hits'] if x[5]])
            while a+5<=end:
                r=rate(side,a,a+5); r['kind']=kind; r['mh']=mh
                r['sq']=sum((ROW.get(e,0)*max(0,min(a+5,y)-max(a,x))/5)**2 for e,x,y in side['life']); a+=5
                if r['cr']>=2 and r['rows']>0 and r['dmg']>0: bins.append(r)
    def show(name,q):
        if len(q)<4: return
        t=lambda k:sum(r[k] for r in q); raw=t('raw')/t('rows'); reach=t('lost')/t('rows'); own=sum(r['ownr'] for r in q)/sum(r['mh'] for r in q)
        net=[(r['lost']-min(r['ownr'],r['lost'])) for r in q]
        dev=math.sqrt(sum((r['lost']-reach*r['rows'])**2 for r in q)/sum(reach*reach*r['sq'] for r in q))
        gap=[max(0.,r['lost']-r['ownr']-r['oth']) for r in q]
        dnet=math.sqrt(max(0,sum((r['lost']-r['ownE']-r['oth']-(reach*r['rows']-(t('ownE')+t('oth'))/t('rows')*r['rows']))**2 for r in q))/sum(reach*reach*r['sq'] for r in q))
        print(f"{name:26} bins {len(q):3} creatures {t('cr')/len(q):4.1f} raw {raw:.2f} reach {reach:.3f} own healing/health {own:.4f} spread of the loss {dev:.2f}, less the healing {dnet:.2f}, load {sum(r['raw']/r['mh'] for r in q)/len(q):.3f}")
    for kind in ('log','key'):
        show(kind,[b for b in bins if b['kind']==kind])
        for a,b in ((2,5),(5,8),(8,12),(12,30)): show(f'{kind} {a}-{b} creatures',[x for x in bins if x['kind']==kind and a<=x['cr']<b])
    for a,b in ((0,3e5),(3e5,6e5),(6e5,9e5),(9e5,3e6)): show(f'both rows {a/1e3:.0f}-{b/1e3:.0f}k',[x for x in bins if a<=x['rows']<b])
import math
fit() if ARGV[1]=='fit' else main()
