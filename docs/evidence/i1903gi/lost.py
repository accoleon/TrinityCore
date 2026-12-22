"""lost.py: target-seconds lost before The Hoardmonger's pull, by cause. A second loses LEVEL less the creatures fighting (summons left out). LEVEL is the reference's mean over the seconds of
the same stretch: route pulls 1-12, then to the boss's pull. One cause a second, the first that holds:
  nobody fights: recovery after a death or wipe / healer hold / walk or gather walk / offering or other
  recovery (fighting with a recovery open), gather walk (the tank draws)
  overlap refused although the next pull fits (beside.py), by the condition that was false; `no route pull to bring` when nothing is left before the carried packs
  gather smaller: the pull brought fewer than LEVEL (forced: by defect A in tc td te tf uf, else by the projection); what is left is the tail."""
import collections, sys, beside as B, state as S
LEVEL = {1: 9.0, 2: 9.0}; DEFECT_A = {"tc", "td", "te", "tf", "uf"}
def causes(n, q):
    end12 = max([q.killed.get(s, 0) for k in range(1, 13) for s in S.ROUTE[k]] + [0]); C = {1: collections.Counter(), 2: collections.Counter()}; N = {1: [0, 0], 2: [0, 0]}
    hold = []; o = None
    for s, d in q.p["healer_hold"]:
        if d["result"] == "held": o = s
        elif o is not None: hold.append((o, s)); o = None
    for t in range(18, int(q.end)):
        part = 1 if t < end12 else 2; F = q.fighting(t, False); N[part][0] += 1; N[part][1] += len(F); lose = LEVEL[part] - len(F)
        if lose <= 0: C[part]["(more than the level)"] += lose; continue
        full, r = q.state(t); c = C[part]
        if not F:
            k = "nobody fights: " + ("recovery" if "recovery" in r else "healer hold" if any(a <= t < b for a, b in hold) else "walk" if "gather or walk" in r else "other")
        elif "recovery" in r: k = "recovery open in the fight"
        elif "gather or walk" in r: k = "gather walk"
        else:
            a, d = B.ask(q, t); ca = [x for x in ("healer's mana under 95%", "forced fight", "an Effigy lives", "a creature off the tank", "fought under 5 s", "a member under 60%", "healer's health under 80%", "tank under 70%") if x in r]
            dec = next((x for x in reversed(q.dec) if x[0] <= t < x[1]), None)
            if a == "fits": k = "overlap fits, refused: " + (ca[0] if len(ca) == 1 else " + ".join(ca) if ca else "asked each second, spike sum (defect A) or patrol")
            elif "farther" in a: k = "next pull out of 80 yd"
            elif "ends a member" in a: k = "overlap rightly refused (projection)"
            elif part == 2 or "carried" in a or "no route" in a: k = "no route pull to bring (offerings, carried packs)"
            else: k = a
        c[k] += lose
    return C, N, end12
if __name__ == "__main__":
    for lvl in (20, 24):
        T = {1: collections.Counter(), 2: collections.Counter()}; print(f"\n+{lvl}: party, route pull 12 dead, boss pulled, creatures a second in each stretch")
        for n, q in B.PARTIES.items():
            if q.p["level"] != lvl: continue
            C, N, e = causes(n, q); print(f"  {n} {e:.0f} {q.end:.0f} {N[1][1]/max(1,N[1][0]):.1f} {N[2][1]/max(1,N[2][0]):.1f} |", "; ".join(f"{k} {v:.0f}" for k, v in C[1].most_common(6)))
            for k in T: T[k] += C[k]
        for k in T:
            s = sum(v for v in T[k].values() if v > 0); print(f" stretch {k}: lost a party {s/6:.0f} target-seconds")
            for c, v in T[k].most_common(): print(f"   {v/6:7.0f}  {100*v/s:4.0f}%  {c}")
