"""Before/after per bot and cooldown: trash casts and first boss cast, beside the reference spec's first casts."""
import json, re, sys, collections
E = sys.argv[1]
SPEC = {104:"Druid-Guardian",73:"Warrior-Protection",270:"Monk-Mistweaver",256:"Priest-Discipline",65:"Paladin-Holy",251:"DeathKnight-Frost",
 70:"Paladin-Retribution",253:"Hunter-BeastMastery",62:"Mage-Arcane",71:"Warrior-Arms",1467:"Evoker-Devastation",72:"Warrior-Fury",
 102:"Druid-Balance",257:"Priest-Holy",258:"Priest-Shadow",64:"Mage-Frost",263:"Shaman-Enhancement",262:"Shaman-Elemental",63:"Mage-Fire",1480:"DemonHunter-Devourer"}
GATED = {(104,102558),(104,50334),(73,107574),(270,325197),(270,322118),(270,443028),(270,322109),(256,10060),(65,31884),(251,279302),(251,1249658),(251,46585),
 (70,31884),(71,107574),(71,228920),(71,227847),(1467,375087),(1467,370553),(1467,357210),(72,1719),(72,107574),(102,194223),(102,391528),(258,10060),(258,228260)}
ALREADY = {(62,365350),(262,114050),(63,190319),(1480,1246167),(1480,1217605),(256,472433),(62,80353),(64,80353)}
ref = {}
for line in open(f"{E}/ref-first-casts.txt"):
    m = re.match(r"== (\S+)", line)
    if m: cur = m.group(1); continue
    m = re.match(r"\s+(\S+)#\d+\s+(.*)", line)
    if not m: continue
    for part in m.group(2).split("; "):
        nm, ts = re.match(r"(.*?) ([\d., ]+)$", part).groups()
        ref.setdefault((cur, m.group(1), nm), []).append(float(ts.split(",")[0]))
def load(p): return json.load(open(p))
pairs = [("Qd8PDF6ZC7MtLWXG#22", "cx", load(f"{E}/before-cx-cooldowns.json"), load(f"{E}/after-cx-cooldowns.json")),
         ("YrXcwT3CxzbGtPQg#1", "p", load(f"{E}/before-p-cooldowns.json"), load(f"{E}/after-p-cooldowns.json"))]
print("spec | cooldown | gate | ref first cast s (per reference player) | before: trash casts / first boss cast s | after: trash casts / first boss cast s")
for code, roster, b, a in pairs:
    print(f"\n== {roster} roster against {code}")
    am = {(r['bot'][:-1] if r['bot'].endswith('g') else r['bot'], r['spell']): r for r in a}
    rows = collections.defaultdict(list)
    for r in b:
        k = (r['spec'], r['spell'])
        # after bot names carry the suffix g (cut to 12 characters): match on spec, spell and roster order
        rows[k].append(r)
    arows = collections.defaultdict(list)
    for r in a: arows[(r['spec'], r['spell'])].append(r)
    for k in sorted(rows, key=lambda k: (SPEC.get(k[0], ''), k[1])):
        bs = sorted(rows[k], key=lambda r: r['bot']); as_ = sorted(arows.get(k, []), key=lambda r: r['bot'])
        if not any(r['trash_casts'] or r['boss_casts'] for r in bs + as_): continue
        sp = SPEC.get(k[0], str(k[0])); nm = bs[0]['name']
        gate = "gated" if k in GATED else ("already" if k in ALREADY else "-")
        rf = ref.get((code, sp, nm)) or [x for kk, x in ref.items() if kk[0] == code and kk[1] == sp and kk[2].split(':')[0] == nm.split(':')[0]]
        rf = sorted(rf if rf and isinstance(rf[0], float) else [y for x in rf for y in x])
        fmt = lambda rs: ", ".join(f"{r['trash_casts']}/{r['first_boss_s'] if r['first_boss_s'] is not None else '-'}" for r in rs)
        print(f"{sp:22} | {nm:30} | {gate:7} | {', '.join(map(str, rf)) or 'not cast':16} | {fmt(bs):40} | {fmt(as_)}")
