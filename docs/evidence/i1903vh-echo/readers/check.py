"""check.py ARCHIVE...: Nalorakk's fights of the wave: time from the first to the last blow on him, every death with the member's health over 6 s, distances, what
stood ready, the longest update of the party in the 6 s before it (a gap of 1000 ms and more is a stall), wipes, and the medians."""
import sqlite3, sys, json, math, collections as C, statistics as S, subprocess, re
NAL = 246404; SP = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety"}
SAVE = {"Subtlety": [5277, 1966, 31224, 185311, 1856], "Arms": [118038, 97462, 202168], "Elemental": [108271], "Holy": [642, 498, 31821], "Blood": [48792, 55233, 48707, 49028]}
EXT = {"Holy": [6940, 1022, 633, 31821], "Arms": [97462], "Blood": [51052], "Elemental": [98008]}
NAME = {5277: "Evasion", 1966: "Feint", 31224: "Cloak of Shadows", 185311: "Crimson Vial", 1856: "Vanish", 118038: "Die by the Sword", 97462: "Rallying Cry", 202168: "Impending Victory", 108271: "Astral Shift", 642: "Divine Shield", 498: "Divine Protection", 31821: "Aura Mastery", 48792: "Icebound Fortitude", 55233: "Vampiric Blood", 48707: "Anti-Magic Shell", 49028: "Dancing Rune Weapon", 6940: "Blessing of Sacrifice", 1022: "Blessing of Protection", 633: "Lay on Hands", 51052: "Anti-Magic Zone", 98008: "Spirit Link Totem"}
CD = {5277: 120, 1966: 15, 31224: 120, 185311: 30, 1856: 120, 118038: 120, 97462: 180, 202168: 25, 108271: 120, 642: 300, 498: 60, 31821: 180, 48792: 120, 55233: 90, 48707: 60, 49028: 120, 6940: 120, 1022: 300, 633: 600, 51052: 180, 98008: 180}
T = []; ndead = nclean = wipes = kills = stalls = 0; after = 0; big = 0
for f in sys.argv[1:]:
    c = sqlite3.connect(f"file:{f}?mode=ro", uri=True)
    for k, run, inst, a, b, res in c.execute("select id,run_id,instance_id,started_ms,ended_ms,result from keystone_run order by started_ms").fetchall():
        mem = {g: (n, SP.get(s, str(s))) for g, n, s in c.execute("select guid,name,spec from keystone_member where keystone_run=?", (k,))}; G = ",".join(map(str, mem)); lab = next(iter(mem.values()))[0][-2:]
        b = b or a + 2000000
        fb, lb = c.execute(f"select min(t),max(t) from damage_done where run_id={run} and guid in ({G}) and target in (select id from unit where entry={NAL}) and t between {a} and {b}").fetchone()
        enc = c.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and encounter_id=3209 and opened_ms between ? and ?", (run, inst, a, b)).fetchall()
        kl = any(e[2] == "kill" for e in enc); kills += kl; wipes += sum(e[2] == "wipe" for e in enc); s = (lb - fb) / 1000 if fb else None
        if kl and len(enc) == 1: T.append(s)
        ts = sorted({t for q in ("member_sample", "damage_taken", "damage_done") for t, in c.execute(f"select t from {q} where run_id={run} and guid in ({G}) and t between {a} and {b}")})
        gaps = [(y, y - x) for x, y in zip(ts, ts[1:]) if y - x >= 1000]; stalls += len(gaps); big = max([big] + [g for _, g in gaps])
        D = c.execute(f"select t,guid,payload from event_row where run_id={run} and feature='death' and type='died' and guid in ({G}) and t between {a} and {b} order by t").fetchall()
        seen = {}; D = [d for d in D if d[0] - seen.get(d[1], -99999) > 5000 and not seen.update({d[1]: d[0]})]
        ndead += len(D); nclean += not D
        print(f"{lab} {res} fight {s if s is None else round(s, 1)} s {[e[2] for e in enc]} deaths {len(D)} stalls {[(round((t - a) / 1000), g) for t, g in gaps]}")
        for t, g, p in D:
            j = json.loads(p); st = max([d for e, d in gaps if t - 6000 <= e <= t + 300], default=0); after += st > 0
            hp = [round(100 * h / max(1, m)) for h, m in c.execute("select hp,max_hp from member_sample where guid=? and t between ? and ? order by t", (g, t - 6000, t))]
            at = lambda q: c.execute("select x/100.0,y/100.0 from member_sample where guid=? and t<=? order by t desc limit 1", (q, t)).fetchone()
            me = at(g); far = {mem[q][1]: round(math.dist(me, at(q))) for q in mem if q != g and at(q)}
            hits = C.Counter(); n = C.Counter()
            for sp, x in c.execute("select spell,health_removed+absorbed from damage_taken where guid=? and t between ? and ?", (g, t - 6000, t + 50)): hits[sp] += x; n[sp] += 1
            def ready(who, sp):
                # last cast in the archive plus the full recovery; the stage's own remainder counts as a cast
                last = max([q for q, x in c.execute("select t,payload from event_row where guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?", (who, a, t)) if json.loads(x).get("spell") == sp], default=None)
                return last is None or (t - last) / 1000 >= CD[sp], None if last is None else round((t - last) / 1000)
            rd = {}
            for sp in SAVE.get(mem[g][1], []): rd[NAME[sp]] = ready(g, sp)
            ex = {}
            for q in mem:
                if q != g:
                    for sp in EXT.get(mem[q][1], []): ex[NAME[sp]] = ready(q, sp)
            forb = c.execute("select t,what,duration_ms from member_aura where guid=? and spell=25771 and t between ? and ? order by t desc limit 1", (g, t - 60000, t)).fetchone()
            print(f"    {(t - a) / 1000:.0f} s of the key, {(t - fb) / 1000 if fb else 0:.1f} s of the fight: {mem[g][1]} by {j.get('killer_name')} {j.get('cause')} {'(AFTER A STALL of %d ms)' % st if st else ''}\n        health {hp}; hits {[(sp, n[sp], round(x / 1e6, 2)) for sp, x in hits.most_common(4)]}; yards {far}\n        own (ready, s since cast) {rd}\n        others' {ex}; Forbearance {bool(forb)}")
print(f"parties {kills} kills, wipes {wipes}, deaths {ndead} ({after} after a stall), parties without a death {nclean}, median time {S.median(T) if T else 0:.1f} s ({min(T):.1f} to {max(T):.1f}), stalls {stalls}, largest {big} ms")
