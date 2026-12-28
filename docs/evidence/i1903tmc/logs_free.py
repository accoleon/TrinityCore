"""logs_free.py FILE...: from `mplus-compare align --on 241869 --watch 246591 --step 1` of a log: each Glacial Tomb that took damage, whether it was struck to
its death (its whole health) or ended before, and the casts that end a root in the 1.5 s round that end."""
import re, sys, collections
BREAK = ("Blessing of Freedom", "Tiger's Lust", "Spirit Walk", "Wraith Walk", "Escape Artist", "Charge", "Bladestorm", "Cat Form", "Bear Form", "Travel Form", "Moonkin Form", "Mount Form", "Blink", "Vanish", "Cloak of Shadows", "Divine Shield",
         "Ice Block", "Dispersion", "Wind Rush Totem", "Anti-Magic Shell", "Avatar", "Ghost Wolf", "Shadowmeld", "Stampeding Roar", "Netherwalk", "Blur", "Icebound Fortitude", "Metamorphosis", "Shadowstep", "Fade", "Wild Charge", "Anti-Magic Zone", "Heroic Leap", "Vengeful Retreat", "Roll", "Grappling Hook")
tot = collections.Counter()
for f in sys.argv[1:]:
    text = open(f).read().splitlines(); tombs = []; casts = collections.defaultdict(list); who = None; first = None
    for l in text:
        c = re.split(r" {2,}", l.strip())
        if c[0] == "Glacial Tomb" and len(c) >= 7: tombs.append((float(c[2]), float(c[3]), float(c[4]), float(c[6].rstrip("k")) * (1000 if c[6].endswith("k") else 1)))
        m = re.match(r"-- (\S+-\S+): casts and damage", l)
        if m: who = m[1]
        elif l.startswith("-- "): who = None
        elif who and len(c) >= 3 and re.match(r"-?\d+$", c[0]) and c[1] == "log":
            for x in re.split(r", ", c[3] if len(c) > 3 and re.match(r"\d+ [A-Z]", c[2]) else c[2]):
                x = re.sub(r" x\d+$", "", x)
                if x in BREAK: casts[who].append((float(c[0]), x))
    print("==", f.split("-")[-1][:-4], "tombs struck", len(tombs)); wave = None; n = collections.Counter()
    for key, a, b, k in sorted(tombs):
        if wave is None or key - wave[0] > 1.6:
            if wave: show()
            wave = [key, a, []]
            def show(w=wave):
                end = max(e for e, _ in w[2]); near = [f"{p.split('-')[1][:8]} {x} {t - w[1]:+.0f}" for p in casts for t, x in casts[p] if w[1] - 2 <= t <= end + 1]
                print(f"  {w[0]:.0f}: tombs struck {len(w[2])}: " + ", ".join(f"{e - w[1]:.1f}{'' if k >= 1100 else ' cast'}" for e, k in sorted(w[2])) + " | " + ", ".join(sorted(near)))
        wave[2].append((b, k)); n["struck to death" if k >= 1100 else "ended before"] += 1
    show(); print("  ", dict(n)); tot += n
print(dict(tot))
