"""struck.py ARCHIVE TOUCHES [RUN]: every spell of Spectral Slash 1255577 on a member (a gap of 14 s begins another), whether the member was put beside the Echo
(TOUCHES, touch.py), its ticks, stacks and lowest health, what protected it and when (auras of member_aura, seconds from the first stack; * by another member),
the orders for it, and for a death what stood ready (the death row)."""
import collections as C, json, re, sqlite3, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[3]) if len(sys.argv) > 3 else c.execute('select max(run_id) from run').fetchone()[0]
NAME = {5277: 'Evasion', 1966: 'Feint', 31224: 'Cloak of Shadows', 185311: 'Crimson Vial', 1856: 'Vanish', 118038: 'Die by the Sword', 97463: 'Rallying Cry', 386208: 'Defensive Stance', 23920: 'Spell Reflection',
        385391: 'Spell Reflection', 190456: 'Ignore Pain', 108271: 'Astral Shift', 325174: 'Spirit Link', 642: 'Divine Shield', 498: 'Divine Protection', 403876: 'Divine Protection', 31821: 'Aura Mastery', 6940: 'Blessing of Sacrifice',
        1022: 'Blessing of Protection', 204018: 'Spellwarding', 48792: 'Icebound Fortitude', 55233: 'Vampiric Blood', 48707: 'Anti-Magic Shell', 145629: 'Anti-Magic Zone', 49028: 'Dancing Rune Weapon', 81256: 'Dancing Rune Weapon',
        20594: 'Stoneform', 65116: 'Stoneform', 432502: 'Sacred Weapon', 432496: 'Holy Bulwark', 432607: 'Holy Bulwark', 198103: 'Earth Elemental', 381755: 'Earth Elemental'}
KICKED = {1255577}
SPEC = {250: 'Blood', 65: 'Holy', 71: 'Arms', 262: 'Elemental', 261: 'Subtlety'}
puts = C.defaultdict(list)
for l in open(sys.argv[2]):
    m = re.match(r'(\d+\.\d+) i\d+ (\w+) .*teleported', l)
    if m: puts[m[2]].append(float(m[1]) * 1000)
mem = {g: (n, SPEC.get(s, s)) for g, n, s in c.execute('select guid,name,spec from keystone_member')}
tot = C.Counter(); used = C.Counter(); out = []
for g, (n, spec) in mem.items():
    t0 = None; groups = []
    for t, hr, ab, hp, mx in c.execute('select t,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and guid=? and spell=1255577 order by t', (run, g)):
        if t0 is None or t - t0 > 2500: groups.append([])
        t0 = t; groups[-1].append((t, hr, ab, hp, mx))
    for grp in groups:
        a, b = grp[0][0], grp[-1][0]; end = a + 16000
        put = any(-300 <= a - p <= 4000 for p in puts[n])
        stacks = c.execute('select max(stacks) from member_aura where run_id=? and guid=? and spell=1255577 and t between ? and ?', (run, g, a - 100, b + 100)).fetchone()[0]
        low = c.execute('select min(100.0*hp/max_hp) from member_sample where run_id=? and guid=? and t between ? and ? and max_hp>0', (run, g, a, b + 1500)).fetchone()[0] or 0
        low = min([low] + [100.0 * (x[3]) / x[4] for x in grp if x[4]])
        dead = c.execute("select t,payload from event_row where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?", (run, g, a, b + 2500)).fetchone()
        prot = []
        for t, sp, by in c.execute('select t,spell,caster from member_aura where run_id=? and guid=? and what=0 and t between ? and ? order by t', (run, g, a - 200, end)):
            if sp in NAME: other = by not in (None, g); prot.append(f"{NAME[sp]}{'*' if other else ''} {(t - a) / 1000:+.1f}"); used[NAME[sp] + ('*' if other else '')] += 1
        before = [NAME[sp] for sp, w in dict(c.execute('select spell,what from member_aura where run_id=? and guid=? and t between ? and ? order by t', (run, g, a - 20000, a - 200))).items() if sp in NAME and w != 2]
        orders = C.Counter()
        for p, in c.execute("select payload from event_row where run_id=? and feature='controller' and type='order' and t between ? and ? and payload like ?", (run, a - 200, end, f'%"target_guid":{g},%')):
            j = json.loads(p)
            if j.get('kind') in ('defensive', 'external') and j['state'] in ('landed', 'refused', 'cancelled'): orders[f"{j['kind']} {j['spell_name']} {j['state']} {j['reason']}".strip()] += 1
        tot['struck'] += 1; tot['put'] += put; tot['two stacks'] += (stacks or 0) > 1; tot['died'] += bool(dead); tot['protected'] += bool(prot or before); tot['below 35'] += low < 35
        out.append((a, f"{n} {spec} {'put' if put else 'own'} hits {len(grp)} stacks {stacks} most {max(x[1] + x[2] for x in grp) / 1e3:.0f}k low {low:.0f}% standing {before} then {prot} orders {dict(orders)}" + (f" DIED +{(dead[0] - a) / 1000:.1f} ready {json.loads(dead[1]).get('ready')}" if dead else '')))
for _, l in sorted(out): print(l)
print(dict(tot)); print(used.most_common())
