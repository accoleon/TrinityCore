"""Critical strike chance and outcome per caster and spell from the `CritRoll` debug lines (Spell::PreprocessSpellLaunch,
logger spells.dmgcalc): the mean chance the roll used against the share that critted, so a low critical share reads as a
low chance or as the roll. usage: critroll.py SERVER_LOG [TARGET_ENTRY]"""
import re, sys, collections
pat = re.compile(r"CritRoll caster (\S+) spell (\d+) target (\d+) chance ([\d.]+) crit (\w+) triggered (\w+)")
entry = sys.argv[2] if len(sys.argv) > 2 else None
acc = collections.defaultdict(lambda: [0, 0.0, 0])
for line in open(sys.argv[1], errors='replace'):
    m = pat.search(line)
    if not m or (entry and m.group(3) != entry):
        continue
    a = acc[(m.group(1), int(m.group(2)))]
    a[0] += 1; a[1] += float(m.group(4)); a[2] += m.group(5) == 'true'
for (caster, spell), (n, chance, crit) in sorted(acc.items(), key=lambda kv: (kv[0][0], -kv[1][0])):
    if n >= 3:
        print(f"{caster:16} {spell:>8} n {n:4} mean chance {chance / n:5.1f}%  crit {crit / n:4.2f}")
