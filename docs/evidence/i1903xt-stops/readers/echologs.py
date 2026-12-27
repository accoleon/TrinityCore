"""echologs.py [full]: every Primal Echo 1246957 of a Grizzled Warbringer 245146 in the stored logs: whom its first blow struck and for how much of the maximum health, the yards from the caster to each player,
the lowest health of each role in the 6 s after it, and what all five cast in the 6 s before and the 6 s after it (casts per player and Echo, by role; defensives and externals one by one)."""
from logbase import *
FULL = 'full' in sys.argv; before, after = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter); n = 0; yards = collections.defaultdict(list); hit = collections.defaultdict(list); low = collections.defaultdict(list); struck = collections.Counter(); present = collections.Counter(); tot = collections.defaultdict(list); deaths = 0; bolts = collections.Counter()
GUARD = 'Divine Protection|Divine Shield|Lay on Hands|Blessing of Sacrifice|Blessing of Protection|Aura Mastery|Barkskin|Ironbark|Survival Instincts|Astral Shift|Cloak of Shadows|Feint|Evasion|Crimson Vial|Die by the Sword|Defensive Stance|Rallying Cry|Ignore Pain|Bitter Immunity|Vampiric Blood|Icebound Fortitude|Anti-Magic Shell|Anti-Magic Zone|Dampen Harm|Diffuse Magic|Fortifying Brew|Celestial Brew|Life Cocoon|Revival|Spirit Link Totem|Healing Tide Totem|Ascendance|Unending Resolve|Dark Pact|Ice Block|Ice Cold|Greater Invisibility|Mirror Image|Blur|Darkness|Desperate Prayer|Pain Suppression|Power Word: Barrier|Guardian Spirit|Divine Hymn|Exhilaration|Aspect of the Turtle|Survival of the Fittest|Renewal|Obsidian Scales|Zephyr|Stoneform|Healthstone|Apotheosis|Fade|Avenging Wrath|Stone Bulwark Totem|Earth Elemental|Touch of Karma|Tranquility|Convoke the Spirits|Tree of Life|Incarnation'.split('|')
for run in RUNS:
    try: L = Log(run); foe = L.ev('Casts', 'Enemies', None, None); take = [e for e in L.ev('DamageTaken', 'Friendlies', None, None) if e['type'] == 'damage']; own = [e for e in L.ev('Casts', 'Friendlies', None, None) if e['type'] == 'cast']; dead = [L.t(e) for e in L.ev('Deaths', 'Friendlies', None, None) if e.get('targetID') in L.pl]
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    nm = lambda i: (L.ab.get(i) or {}).get('name', i) if isinstance(L.ab.get(i), dict) else L.ab.get(i) or i
    for e in foe:
        if e['type'] != 'cast' or e['abilityGameID'] != 1246957 or L.ent(e.get('sourceID')) != 245146: continue
        t = L.t(e); n += 1; line = []
        src = L.at(f"{e['sourceID']}.{e.get('sourceInstance') or 1}", t, 2) or L.at(f"{e['sourceID']}.{e.get('sourceInstance') or 0}", t, 2)
        deaths += sum(1 for d in dead if t <= d <= t + 6)
        for g in L.pl:
            role = L.pl[g]['role']; present[role] += 1
            p = L.at(g, t); d = math.dist(p, src) if p and src else None
            if d is not None: yards[role].append(d)
            b = [x for x in take if x['targetID'] == g and -.2 <= L.t(x) - t <= 6]
            first = [x for x in b if x['abilityGameID'] == 1246957 and L.t(x) - t < .5]
            if first: struck[role] += 1; x = first[0]; hit[role].append(((x.get('amount') or 0) + (x.get('absorbed') or 0)) / max(1, x.get('maxHitPoints') or 1e9))
            m = [(x.get('hitPoints') or 0) / max(1, x.get('maxHitPoints') or 1e9) for x in b if x.get('maxHitPoints')]
            if m: low[role].append(min(m))
            tot[role].append(sum((x.get('amount') or 0) for x in b) / max([x.get('maxHitPoints') or 1 for x in b] + [1]))
            for c, a, z in ((before, t - 6, t), (after, t, t + 6)):
                for x in own:
                    if x['sourceID'] == g and a <= L.t(x) < z: c[role, L.spec(g)][nm(x['abilityGameID'])] += 1
            if FULL: line.append(f"{role} {L.spec(g)} {'-' if d is None else '%.0f yd' % d} hit {hit[role][-1] if first else 0:.2f} low {min(m) if m else 1:.2f}: " + ', '.join(f"{L.t(x) - t:+.1f} {nm(x['abilityGameID'])}" for x in own if x['sourceID'] == g and abs(L.t(x) - t) <= 6 and nm(x['abilityGameID']) in GUARD))
        if FULL: print(f"{run} {t:.1f}\n   " + '\n   '.join(line))
q = lambda v, p: sorted(v)[min(len(v) - 1, int(len(v) * p))]
print('Primal Echoes', n, 'deaths within 6 s', deaths)
for r in present: print(r, 'present', present[r], 'struck', struck[r], 'yards to the caster p10/median/p90', *(('%.0f %.0f %.0f' % (q(yards[r], .1), q(yards[r], .5), q(yards[r], .9)) if yards[r] else '-',)), 'hit of max health median/p90 %.2f %.2f' % (q(hit[r], .5), q(hit[r], .9)) if hit[r] else '', 'lowest health p10/median %.2f %.2f' % (q(low[r], .1), q(low[r], .5)), 'health removed in 6 s median/p90 %.2f %.2f' % (q(tot[r], .5), q(tot[r], .9)))
for nme, c in (('before', before), ('after', after)):
    for k in sorted(c): print(nme, *k, ', '.join(f"{a} {v}" for a, v in c[k].most_common(14))); print('      guards:', ', '.join(f"{a} {v}" for a, v in c[k].most_common() if a in GUARD) or 'none')
