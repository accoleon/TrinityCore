#!/usr/bin/env python3
"""The healer's casts while a member is endangered: the rows' own condition replayed over the healer's projection reads.

Usage: danger.py DB[:RUN,..] ...    Window: key start to the first wipe, seconds with the healer alive.
Endangered (264_restoration.dsl): within 40 yd (not checked here), projected 0, or health <= 80 and projected <= 20, or health
<= 50 and projected <= 35 percent. A read (Combat.heal.projection, one a second per member) holds for 1 s; each cast start in a
second with an endangered member counts once: `rescue` = Healing Wave, Riptide or Unleash Life on an endangered member, `chain`
= Chain Heal, `other heal`, `totem`, `dispel`, `damage`, `buff/off-gcd`. Then per endangered episode (reads at most 1.5 s apart
of one member): the length, whether a rescue cast started in it, and whether the member died in it or within 2 s after."""
import statistics, sys
from collections import Counter, defaultdict
import healsplit as H
m = H.m
E = lambda now, pr: pr <= 0 or (now <= 80 and pr <= 20) or (now <= 50 and pr <= 35)
C, N, ep, secs, multi, total = Counter(), Counter(), [], 0, Counter(), 0
for a in sys.argv[1:]:
    for p in m.Ours(a).parties(24):
        o = p.db; t1 = min(p.wipes[:1] + [p.last]); g = list(p.members); h = p.by_role("healer")[0]; name = {v["name"]: k for k, v in p.members.items()}
        kills = [(t, k) for t, k, d in o.rows(g, "damage", "taken", p.start, t1, p.run) if d.get("killed")]
        end = min([t for t, k in kills if k == h] + [t1])
        cur = defaultdict(list); sec = defaultdict(set)
        for t, _, d in o.rows([h], "heal", "projection", p.start, end, p.run):
            if d["now_pct"] > 0 and E(d["now_pct"], d["projected_pct"]):
                sec[t // 1000].add(d["member_guid"]); v = cur[d["member_guid"]]
                if v and t - v[-1][1] <= 1500: v[-1][1] = t
                else: v.append([t, t])
        total += len({t // 1000 for t, _, d in o.rows([h], "heal", "projection", p.start, end, p.run)})
        secs += len(sec)
        for s in sec.values(): multi[min(len(s), 4)] += 1
        casts = []
        for t, _, d in o.rows([h], "rotation", ("cast_verified", "cast_unverified"), p.start, end + 3000, p.run):
            if d.get("why") in m.NOT_CAST or d.get("why") == "cancelled_by_core": continue
            casts.append((t - (d.get("read_ms") or 0), d["spell"], name.get(d.get("target"))))
        for t, s, k in casts:
            e = sec.get(t // 1000)
            if not e: continue
            c = ("rescue" if k in e else "other heal") if s in (77472, 8004, 61295, 73685) else "chain" if s == 1064 else "dispel" if s == 77130 else "damage" if s in H.DMG else "totem" if s in H.HEAL else "buff/off-gcd"
            C[c] += 1
        for k, v in cur.items():
            for a_, b_ in v:
                r = any(a_ - 100 <= t <= b_ + 1000 and kk == k and s in (77472, 8004, 61295, 73685) for t, s, kk in casts)
                hw = any(a_ - 100 <= t <= b_ + 1000 and kk == k and s in (77472, 8004) for t, s, kk in casts)
                ep.append(((b_ - a_) / 1000 + 1, r, hw, any(kk == k and a_ <= t <= b_ + 2000 for t, kk in kills)))
n = sum(v for k, v in C.items() if k != "buff/off-gcd")
print(f"seconds with an endangered member {secs} of {total} read ({secs/total:.3f}); members endangered at once: " + ", ".join(f"{k}: {v}" for k, v in sorted(multi.items())))
print("casts in them: " + ", ".join(f"{k} {v} ({v/n:.2f})" for k, v in C.most_common() if k != "buff/off-gcd") + f"; off the global cooldown or buffs {C['buff/off-gcd']}")
print(f"episodes {len(ep)}, median length {statistics.median(e[0] for e in ep):.1f} s; a rescue cast in {sum(e[1] for e in ep)/len(ep):.2f}, a Healing Wave on the member in {sum(e[2] for e in ep)/len(ep):.2f}; died {sum(e[3] for e in ep)} ({sum(e[3] for e in ep)/len(ep):.2f}); died with no Healing Wave on it {sum(e[3] and not e[2] for e in ep)}")
