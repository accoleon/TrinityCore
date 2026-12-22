#!/usr/bin/env python3
"""Every kick order accepted for an open cast and not pressed: what its member did meanwhile. And every stop order: what came of it.

usage: unpressed.py EVENTS.sqlite CASTS.json [--stops] [--brief]
"""
import argparse, collections, json, math, sqlite3
ap = argparse.ArgumentParser(); ap.add_argument("db"); ap.add_argument("json"); ap.add_argument("--stops", action="store_true"); ap.add_argument("--causes", action="store_true"); ap.add_argument("--names"); ap.add_argument("--finished", action="store_true")
a = ap.parse_args()
db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
names = {(run, n): g for run, in db.execute("select run_id from run") for g, n in db.execute("select guid,name from bot")}
if a.names:
    names.update({(int(run), n): int(g) for run, bots in json.load(open(a.names)).items() for g, n in bots.items()})
casts = json.load(open(a.json))
class Names(dict):                      # a bot staged before a restart keeps its guid in the next run
    def __missing__(self, key):
        near = [(abs(r - key[0]), g) for (r, n), g in self.items() if n == key[1]]
        return min(near)[1] if near else -1
names = Names(names)
def ev(g, t0, t1):
    for t, x, y, f, ty, p in db.execute("select t,x,y,feature,type,payload from event where guid=? and t between ? and ? order by id", (g, t0, t1)):
        yield t, x, y, f, ty, json.loads(p)
def note(f, ty, p):
    if f == "owner" and ty in ("claim", "release"): return f"{ty}:{p['owner']}/{p.get('caller')}" + (f"({p.get('why')})" if ty == "release" else "")
    if f == "owner" and ty == "refused": return f"MOVE_REFUSED {p['asker']}<{p['owner']}"
    if f == "rotation" and ty == "cast" and p.get("what") == "not_cast": return f"not_cast:{p['spell']}:{p['gate']}"
    if f == "rotation" and ty == "cast" and p.get("what") in ("moving_cast", "refused", "failed"): return f"{p['what']}:{p.get('spell')}"
    if f == "rotation" and ty == "cast_verified": return f"cast:{p['spell']}"
    if f == "rotation" and ty == "cast_refused": return f"REFUSED:{p.get('spell')}:{p.get('result', p.get('reason'))}"
    if f == "timeline" and ty.startswith("kick_step"): return f"{ty}({p.get('distance', p.get('why', p.get('away_ms')))})"
    if f == "rotation" and ty in ("stop_cast", "stop_dropped", "stop_walk", "interrupt_outcome"): return f"{ty}:{p.get('why', p.get('result'))}"
    if f == "cooldown" and ty == "cast": return f"cd:{p['spell']}"
    if f in ("knockback", "death"): return f"{f}.{ty}"
    if f == "avoid" and ty == "hazard": return f"hz:{p.get('what')}:{p.get('spell')}"
    if f == "pull" and ty == "move_refused": return f"pull.move_refused:{p.get('kind')}:{p.get('why', p.get('reason'))}"
    if f == "encounter" and ty in ("walk_out", "move", "stand", "carried"): return f"enc.{ty}:{p.get('why', p.get('what'))}"
    if f == "knockback": return f"knockback.{ty}"
    return None
if a.stops:
    res = collections.Counter(); byspell = collections.Counter()
    for c in casts:
        if not c["stop"]: continue
        dt, bot, spell = c["stop"]; g = names[(c["run"], bot)]; t0 = c["t"] + dt
        got = "nothing"
        for t, x, y, f, ty, p in ev(g, t0 - 5, c["t"] + c["ms"] + 1200):
            if f == "rotation" and ty in ("stop_cast", "stop_dropped"): got = f"{ty}/{p['why']}"; at = t - t0; break
        else: at = -1
        left = c["ms"] - dt
        res[(spell, got, c["end"])] += 1
        print(c["t"], bot, spell, c["spell"], f"ordered {left} ms before the end, {got} after {at} ms ->", c["end"])
        if c["end"] == "finished":
            print("     ", " ".join(f"{t-t0}:{n}" for t, x, y, f, ty, p in ev(g, t0 - 1500, c['t'] + c['ms'] + 300) if (n := note(f, ty, p))))
    for k, n in res.most_common(): print(n, *k)
elif a.causes:
    ticks = [t for t, in db.execute("select t from event where run_id>0 order by t")]
    import bisect
    def stall(t0, t1):                  # the longest silence of the whole server between two moments: a world tick that long
        i, j = bisect.bisect_left(ticks, t0) - 1, bisect.bisect_right(ticks, t1) + 1
        w = ticks[max(i, 0):j]
        return max((b - a for a, b in zip(w, w[1:])), default=0)
    tab, dmg, dead, ex = collections.Counter(), collections.Counter(), collections.Counter(), {}
    total = pressed = 0
    for c in casts:
        for o in c["orders"]:
            total += 1
            states = {s for _, s, _ in o["states"]}
            if states & {"fired", "landed"}: pressed += 1; continue
            g = names[(c["run"], o["bot"])]; t1, st, why = o["states"][-1]; t0 = max(o["states"][0][0], 0)
            last = o is max(c["orders"], key=lambda q: q["id"])
            notes = [n for t, x, y, f, ty, p in ev(g, c["t"] + t0 - 50, c["t"] + t1 + 60) if (n := note(f, ty, p))]
            gate = [n for n in notes if n.startswith(f"not_cast:{o['kick']}:")]
            if why in ("cast_ended", "caster_dead", "other_interrupt", "dead", "stunned"): k = why
            elif why == "other_order" and c["stop"] and abs(c["stop"][0] - t1) < 60: k = "taken over by a stop order"
            elif why == "other_order": k = "handed to another kicker"
            elif stall(c["t"] + t0, c["t"] + t1) > 600: k = "server tick over 600 ms"
            elif gate: k = "gate " + gate[0].split(":")[2]
            elif t1 - t0 < 450 and why == "deadline": k = "ordered under 450 ms before the end"
            elif why == "cooldown": k = "kick spent on another cast"
            elif any("move_refused" in n or "kick_step_refused" in n for n in notes): k = "walk refused"
            elif any(n.startswith(("claim:hazard", "hz:ground")) for n in notes): k = "hazard walk"
            elif o["predicted"] and why == "range" and t1 < 700: k = "predicted order, kicker away as the cast opened"
            elif any("Escort" in n for n in notes): k = "escort holds the step in"
            else: k = "stands or walks out of reach"
            tab[(k, why, c["end"] if last else "handed on")] += 1
            ex.setdefault((k, why, c["end"] if last else "handed on"), (c["t"], o["bot"]))
            if last and c["end"] == "finished": dmg[k] += c.get("dmg", 0); dead[k] += len(c.get("killed") or [])
    print(f"{total} orders bound to a cast, {pressed} pressed")
    for (k, why, end), n in tab.most_common(): print(f"  {n:4} {k:46} {why:16} {end:10} e.g. {ex[(k, why, end)]}")
    print("damage and deaths of the casts that finished on them:")
    for k, v in dmg.most_common(): print(f"  {v/1e6:6.1f} M {dead[k]:3} deaths  {k}")
else:
    for c in casts:
        for o in sorted(c["orders"], key=lambda q: q["id"]):
            if any(s == "fired" or s == "landed" for _, s, _ in o["states"]) or (a.finished and c["end"] != "finished"): continue
            g = names[(c["run"], o["bot"])]; end = o["states"][-1]
            print(f"\n{c['t']} i{c['inst']} {c['entry']} {c['spell']} {c['ms']} ms rank {c['rank']} -> {c['end']}{'/'+str(c.get('by')) if c.get('by') else ''} | {o['bot']} kick {o['kick']} {'step_in ' if o['step'] else ''}" + " ".join(f"{t}:{s}{'/'+r if r else ''}" for t, s, r in o["states"]) + (f" stop {c['stop']}" if c['stop'] else ""))
            out = []; lastd = None
            for t, x, y, f, ty, p in ev(g, c["t"] + max(-300, o["states"][0][0]) - 900, c["t"] + end[0] + 60):
                if x is not None:
                    d = round(math.dist((x, y), (c["cx"], c["cy"])))
                    if d != lastd: out.append(f"[{d}yd]"); lastd = d
                n = note(f, ty, p)
                if n and (not out or not out[-1].endswith(n)): out.append(f"{t-c['t']}:{n}")
            print("   ", " ".join(out)[:1500])
