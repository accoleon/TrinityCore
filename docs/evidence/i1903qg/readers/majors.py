"""majors.py S.pkl: major cooldowns: casts a combat minute (whole key), where they fall (boss, trash) and creatures alive over the 20 s after the cast on trash (median); share of the key's combat seconds inside 20 s of one."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); NM = S["26968381"].s["names"]
M = [("Arms", (107574,), "Avatar"), ("Arms", (227847, 446035), "Bladestorm"), ("Arms", (167105,), "Colossus Smash"), ("Elemental", (114050, 1219480), "Ascendance"), ("Elemental", (191634,), "Stormkeeper"), ("Elemental", (443454,), "Ancestral Swiftness"), ("Elemental", (470411, 470057), "Voltaic Blaze"),
     ("Elemental", (192222, 462620, 61882), "Earthquake"), ("Subtlety", (121471,), "Shadow Blades"), ("Subtlety", (185313,), "Shadow Dance"), ("Subtlety", (280719,), "Secret Technique"), ("Subtlety", (426591,), "Goremaw's Bite"), ("Blood", (49028,), "Dancing Rune Weapon"), ("Blood", (43265,), "Death and Decay"), ("Holy", (31884,), "Avenging Wrath")]
for sp, ids, nm in M:
    out = []
    for k, ss in G.items():
        n = 0; b = 0; al = []; f = 0
        for x in ss:
            f += sum(x.fight); last = -9
            for t, s in sorted(x.s["c"][sp]):
                if s in ids and t - last > .7:
                    last = t; n += 1; i = int(t)
                    if x.inboss[min(i, x.n)]: b += 1
                    else: al.append(st.mean(len(x.alive[j]) for j in range(i, i + 20)))
        out.append(f"{60 * n / f:.2f}/min {n / len(ss):4.1f} a key ({100 * b / max(1, n):.0f}% boss) on {st.median(al) if al else 0:.1f}")
    print(f"{sp:9} {nm:20} | " + " | ".join(out))
