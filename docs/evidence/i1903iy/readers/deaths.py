"""Every death of each pull: damage of the last 8 s, the member's own defensives and potions, the healer's mana and state, tornado touches. usage: deaths.py DB RUN NAME"""
import sys, os, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
for p in load(sys.argv[1], int(sys.argv[2]), sys.argv[3], ("Combat.damage", "Combat.heal", "Combat.death", "Combat.timeline", "Combat.cooldown", "Items.consumable", "Combat.rotation")):
    print(f"== {p['tag']} {p['result']} {p['len']:.0f} s")
    for t, g, k, ty, x, y, d in p["ev"]:
        if k != "Combat.death" or ty != "died": continue
        mx = d.get("bot_max_hp") or 1; h = C.Counter(); n = C.Counter()
        for u, gg, kk, tt, _, _, e in p["ev"]:
            if gg == g and kk == "Combat.damage" and tt == "taken" and t - 8 <= u <= t + .1:
                s = "%s %s" % (e.get("source"), e.get("spell_name") or e.get("spell") or "melee"); h[s] += e.get("damage") or 0; n[s] += 1
        heal = sum((e.get("effective") or 0) for u, gg, kk, tt, _, _, e in p["ev"] if kk == "Combat.heal" and tt == "done" and t - 8 <= u <= t and str(e.get("target_guid", "")).endswith("%X" % g))
        own = [(round(u - t), e.get("spell_name")) for u, gg, kk, tt, _, _, e in p["ev"] if gg == g and tt == "defensive" and t - 40 <= u <= t]
        grp = [(round(u - t), e.get("spell_name")) for u, gg, kk, tt, _, _, e in p["ev"] if tt == "group_cooldown" and t - 20 <= u <= t]
        pot = [round(u - t) for u, gg, kk, tt, _, _, e in p["ev"] if gg == g and kk == "Items.consumable" and tt == "used" and u <= t]
        print(f"  {t:4.0f} s {role(p, g):6} max {mx/1e6:.2f}M; 8 s:", ", ".join(f"{s} x{n[s]} {100*v/mx:.0f}%" for s, v in h.most_common(5)), f"| healed {100*heal/mx:.0f}% | own {own} group {grp} potion {pot}")
