"""deaths.py PICKLES [-v]: every death: party, second of the key, member, stretch, seconds since the fight began (gaps up to 5 s closed) and since the chain's stand, creatures engaged and alive, killing blow,
its last 8 s of loss by spell in percent of maximum health (hits / healed), tank alive or how long dead, what stood ready and unused, and the framework's last rows on it (defensive_hit, external_wait, battle_res_hold)."""
import sys, collections as C, statistics as st
import mj, keys
S = {"Blood": {55233: ("Vampiric Blood", 90), 48792: ("Icebound Fortitude", 120), 48707: ("Anti-Magic Shell", 60), 49028: ("Dancing Rune Weapon", 90), 49039: ("Lichborne", 120)},
     "Holy": {498: ("Divine Protection", 60), 642: ("Divine Shield", 210), 633: ("Lay on Hands", 420)},
     "Arms": {118038: ("Die by the Sword", 120), 97462: ("Rallying Cry", 180)}, "ArmsOld": {118038: ("Die by the Sword", 120), 97462: ("Rallying Cry", 180)},
     "Elemental": {108271: ("Astral Shift", 120), 198103: ("Earth Elemental", 300)}, "Restoration": {108271: ("Astral Shift", 120), 98008: ("Spirit Link Totem", 180)},
     "Subtlety": {31224: ("Cloak of Shadows", 120), 5277: ("Evasion", 120), 1966: ("Feint", 15), 185311: ("Crimson Vial", 30)}, "Outlaw": {31224: ("Cloak of Shadows", 120), 5277: ("Evasion", 120), 1966: ("Feint", 15), 185311: ("Crimson Vial", 30)},
     "Feral": {22812: ("Barkskin", 60), 61336: ("Survival Instincts", 180), 22842: ("Frenzied Regeneration", 36)}, "Brewmaster": {115203: ("Fortifying Brew", 180), 322507: ("Celestial Infusion", 45), 115176: ("Zen Meditation", 300)}}
EXT = {"Holy": {6940: ("Blessing of Sacrifice", 120), 1022: ("Blessing of Protection", 300), 633: ("Lay on Hands", 420), 31821: ("Aura Mastery", 180)}, "Restoration": {98008: ("Spirit Link Totem", 180)}}
DWARF = {"Blood", "Holy", "Elemental", "Subtlety"}
def uses(P):
    u = C.defaultdict(list)
    for t, g, f, y, d, x, z in P["ev"]:
        if (f, y) in (("rotation", "cast_verified"), ("rotation", "defensive_order"), ("cooldown", "cast"), ("rotation", "after_tank_cast"), ("rotation", "external_cast"), ("rotation", "cast_unverified")) and d.get("what") != "refused" and d.get("spell"): u[g, int(d["spell"])].append(t)
    return u
def names(P):
    n = {}
    for t, g, f, y, d, x, z in P["ev"]:
        if f == "damage" and y == "taken": n[d.get("spell")] = d.get("spell_name") or n.get(d.get("spell"), "")
    return n
def rows(P):
    o = keys.build(P); ev = P["ev"]; mem = P["mem"]; u = uses(P); tank = next(g for g in mem if mj.role(mem[g]) == "tank"); heal = next(g for g in mem if mj.role(mem[g]) == "healer")
    m = keys.marks(o["kill"], o["end"]); stands = [e[0] for e in ev if e[2] == "pull" and e[3] == "chain" and e[4].get("result") == "stand"]; ups = [(e[0], e[1]) for e in ev if e[2] == "death" and e[3] == "revived"]
    eng = {}; kd = {}
    for e in ev:
        if e[2] == "pull" and e[3] == "engaged": eng.setdefault(e[4].get("guid"), (e[0], e[4].get("name")))
        if e[2] == "damage" and e[3] == "done" and e[4].get("killed"): kd[e[4]["target_guid"]] = e[0]
    out = []
    down = lambda g, t: max((a for a, h in o["died"] if h == g and a < t - .001), default=None) if not any(h == g and a > max((x for x, k in o["died"] if k == g and x < t - .001), default=1e9) and a <= t for a, h in ups) else None
    for t, g in o["died"]:
        sec = next((nm for nm, a, b, *_ in o["enc"] if a <= t <= (b or 1e9) + 3), None)
        if not sec: sec = next((keys.STR[2 * k] for k, b in enumerate(keys.BOSS) if not o["kill"][b] or o["kill"][b][1] > t), "after Nalorakk")
        f = next((a for a, b in o["fights"] if a <= t <= b + 3), None); sd = max((s for s in stands if s <= t), default=None)
        tk = [e for e in ev if e[1] == g and e[2] == "damage" and e[3] == "taken" and t - 8 <= e[0] <= t + .3]; hl = [e for e in ev if e[2] == "heal" and e[3] == "done" and e[4].get("target_guid", "") and t - 8 <= e[0] <= t and int(e[4]["target_guid"].split("-")[-1], 16) == g]
        mx = max((e[4].get("max_hp") or 1 for e in tk), default=1); by = C.Counter(); nh = C.Counter()
        for e in tk: k = ((e[4].get("source") or "?"), e[4].get("spell") or 0); by[k] += (e[4].get("health_removed") or 0); nh[k] += 1
        last = next((e for e in reversed(tk) if e[4].get("killed")), tk[-1] if tk else None); al = [n for q, (a, n) in eng.items() if a <= t and t - a < 200 and (q not in kd or kd[q] > t) and (f is None or a >= f - 1)]
        td = down(tank, t); hd = down(heal, t); rd = []; pr = []
        who = dict(S.get(mem[g], {}));
        if mem[g] in DWARF: who[20594] = ("Stoneform", 120)
        for sp, (nm, cd) in who.items():
            l = max((a for a in u[g, sp] if a <= t), default=None)
            if l is None or t - l >= cd: rd.append(nm)
            elif t - l <= 10: pr.append(f"{nm} -{t - l:.0f}s")
        ex = []
        if g != heal and hd is None:
            for sp, (nm, cd) in EXT.get(mem[heal], {}).items():
                l = max((a for a in u[heal, sp] if a <= t), default=None)
                if l is None or t - l >= cd: ex.append(nm)
        fw = [e for e in ev if e[1] == g and e[2] == "controller" and e[3] in ("defensive_hit", "external_wait") and t - 6 <= e[0] <= t + 3]
        out.append(dict(s=P["s"], lv=P["lv"], t=t, who=mem[g], role=mj.role(mem[g]), sec=sec, f=t - f if f is not None else None, st=t - sd if sd is not None and (f is None or sd >= f - 5) else None, alive=C.Counter(al), kill=((last[4].get("source") or "?"), last[4].get("spell") or 0) if last else None, by=by, nh=nh, mx=mx,
                        healed=sum(e[4].get("effective") or 0 for e in hl), tank=None if td is None else t - td, healer=None if hd is None else t - hd, ready=rd, pressed=pr, ext=ex, fw=fw, wipe=any(0 <= w - t < 40 for w in o["wipes"]), hp8=100 * (tk[0][4].get("hp") or 0) / mx if tk else None))
    return out
if __name__ == "__main__":
    A = [r for P in mj.load(sys.argv[1]) for r in rows(P)]
    A.sort(key=lambda r: (r["lv"], r["s"], r["t"])); n1 = C.Counter()
    for r in A:
        pc = lambda v: f"{100 * v / r['mx']:.0f}%"
        r["first"] = not any(q["s"] == r["s"] and 0 < r["t"] - q["t"] < 30 for q in A); n1[r["lv"], r["sec"], r["kill"]] += 1
        print(f"{r['s']} +{r['lv']} {r['t']:.0f} {r['who']}{' FIRST' if r['first'] else ''}{' wipe' if r['wipe'] else ''} | {r['sec']} fight +{r['f'] or -1:.0f} stand {'-' if r['st'] is None else '+%.0f' % r['st']} | by {r['kill']} | alive {dict(r['alive'])} | " + ", ".join(f"{k[0]} {k[1]} x{r['nh'][k]} {pc(v)}" for k, v in r["by"].most_common(4)) + f" healed {pc(r['healed'])} | tank {'stands' if r['tank'] is None else 'dead %.0f s' % r['tank']}, healer {'stands' if r['healer'] is None else 'dead %.0f s' % r['healer']} | ready {r['ready']} pressed {r['pressed']} healer's {r['ext']} | "
              + "; ".join(f"{e[3]} {e[0] - r['t']:+.1f} " + " ".join(f"{k}={e[4][k]}" for k in ("driver_spell", "projected_pct", "why", "need", "order_state", "order_reason", "spell", "none_why") if e[4].get(k) not in (None, "", 0)) for e in r["fw"][-3:]))
    print("\ndeaths by key level, stretch and killing blow (first deaths of a fight in brackets)")
    F = C.Counter((r["lv"], r["sec"], r["kill"]) for r in A if r["first"])
    for k, v in n1.most_common(): print(v, f"({F[k]})", k)
