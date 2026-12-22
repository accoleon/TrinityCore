"""common.py: the first gather of every party and of the reference 26582959 in one form, second 0 = the tank's stand.
load(DB, RUN, SUFFIXES) and reference() give dicts of rows: taken (t, member, spell, removed, absorbed, source name, source entry, source key,
max health), done (t, member, spell, amount, target entry, target key), heal (t, target, healer, effective, overheal, spell, absorb), casts (t, member, spell),
deaths (t, member), auras (t, member, spell, what), mana (t, member, percent)."""
import sqlite3, json, sys, collections as C, os, pickle, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
CODE = {"Viad": "tank", "Kuko": "healer", "Tufl": "Feral", "Tret": "Arms", "Saed": "Outlaw"}
ORDER = list(CODE.values())
SPIRIT, EFFIGY, STRIKER, GATHERER, TENDER, MATRIARCH, YEARLING = 245855, 245567, 241816, 241813, 241814, 241808, 241809

def load(db, run, suffixes, lo=-60, hi=200, chain=12, first=None):
    """first: the lowest guid of the first suffix's party where the `bot` table holds a later run's names (five guids a party)."""
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); names = dict(c.execute("select guid,name from bot")); out = {}
    for sfx in suffixes:
        mem = {first + 5 * suffixes.index(sfx) + i: m for i, m in enumerate(ORDER)} if first else {g: CODE[n[:4]] for g, n in names.items() if n.endswith(sfx) and n[:4] in CODE}
        q = ",".join(map(str, mem)); full = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarrei", "Saedraglia"]; byname = {a + sfx: m for a, m in zip(full, ORDER)}
        ch = [(t, json.loads(p)) for t, p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='pull' and type='chain' order by t", (run,))]
        T = next((t for t, d in ch if d["result"] == "stand" and d["chain"] == chain), None)
        cb = next((t for t, d in ch if d["result"] == "collapse_begin" and d["chain"] == chain), None)
        T = cb or T
        if T is None: print(sfx, "no stand", file=sys.stderr); continue
        P = C.defaultdict(list); P["name"] = sfx; P["T"] = T; P["guid"] = {m: g for g, m in mem.items()}
        inst = None
        for t, g, f, y, p, x, yy in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({q}) and t between ? and ? order by t,id", (run, T + lo * 1000, T + hi * 1000)):
            s = (t - T) / 1000; m = mem[g]; k = f + "." + y; d = json.loads(p)
            if x is not None: P["pos"].append((s, m, x, yy))
            if k == "damage.done": P["done"].append((s, m, d["spell"], d["amount"], d.get("target_entry"), d.get("target_guid"), d.get("killed")))
            elif k == "damage.taken":
                P["taken"].append((s, m, d.get("spell", 0), d.get("health_removed", 0), d.get("absorbed", 0), d.get("source") or "?", d.get("source_entry"), d.get("source_guid"), d.get("max_hp"), d.get("original", 0), d.get("outcome"), d.get("hp"), d.get("staggered", 0), d.get("absorbs", "")))
            elif k == "heal.done":
                tm = byname.get(d.get("target"))
                if tm: P["heal"].append((s, tm, m, d.get("effective", 0), d.get("overheal", 0), d.get("spell"), d.get("absorbed", 0)))
            elif k == "rotation.cast_verified": P["casts"].append((s, m, d["spell"], d.get("target_entry"), d.get("target"), d.get("power_before")))
            elif k == "death.died": P["deaths"].append((s, m, d))
            elif k == "metrics.aura": P["auras"].append((s, m, d["spell"], d["what"], d.get("stacks"), d.get("remaining_ms")))
            elif k == "damage.stagger_cleared": P["cleared"].append((s, d["spell"], d["amount"], d["pool_before"]))
            elif k == "pull.stand_pack":
                U = [u.split(":") for u in d["units"].split(";") if u]; P["pack"].append((s, d, U)); inst = d["instance_id"]
            elif k == "wipe.wipe" and d.get("result") == "detected" and s > 0: P["wipe"].append(s)
            elif k not in ("heal.projection",): P["other"].append((s, m, k, d))
        for t, y, p in c.execute("select t,type,payload from event where run_id=? and feature='timeline' and type in ('enemy_cast','enemy_cast_begin','enemy_heal') and t between ? and ? order by t", (run, T + lo * 1000, T + hi * 1000)):
            d = json.loads(p)
            if d.get("instance_id") == inst: P["enemy"].append(((t - T) / 1000, y, d.get("caster_entry"), d.get("caster_guid"), d.get("spell"), d))
        out[sfx] = dict(P)
    return out

def reference(T0=31.0, lo=-60, hi=200):
    from lib import ref
    r = ref("26582959"); ACT, ABIL = r.master(); pl = r.players()
    own = {a: v.get("petOwner") for a, v in ACT.items() if v.get("petOwner")}
    who = {a: ("tank" if v["role"] == "tank" else "healer" if v["role"] == "healer" else v["spec"].split("-")[1]) for a, v in pl.items()}
    ent = lambda a: ACT.get(a, {}).get("gameID"); P = C.defaultdict(list); P["name"] = "ref"; P["T"] = T0
    f = lambda e: r.fs(e["timestamp"]) - T0
    ok = lambda e: lo <= f(e) <= hi
    mp = {}
    for dt in ("DamageTaken", "Healing", "Casts", "DamageDone"):
        try: evs = r.events(dt, "Friendlies", check=False)
        except Exception as x: print(dt, x, file=sys.stderr); continue
        for e in evs:
            if e.get("maxHitPoints") and e.get("resourceActor") == 2 and e.get("targetID") in who: mp[who[e["targetID"]]] = e["maxHitPoints"]
            if e.get("maxHitPoints") and e.get("resourceActor") == 1 and e.get("sourceID") in who: mp[who[e["sourceID"]]] = e["maxHitPoints"]
    P["maxhp"] = mp
    for e in r.events("DamageTaken", "Enemies", check=False):
        s = own.get(e.get("sourceID"), e.get("sourceID"))
        if ok(e) and s in who and ACT.get(e.get("targetID"), {}).get("type") == "NPC" and not own.get(e.get("targetID")):
            P["done"].append((f(e), who[s], e.get("abilityGameID"), e.get("amount", 0) + e.get("absorbed", 0), ent(e["targetID"]), (e["targetID"], e.get("targetInstance") or 0), e.get("overkill") is not None and e.get("overkill") > 0))
    HT = {0: "miss", 7: "dodge", 8: "parry"}
    for e in r.events("DamageTaken", "Friendlies", check=False):
        if ok(e) and e.get("targetID") in who:
            P["taken"].append((f(e), who[e["targetID"]], e.get("abilityGameID"), e.get("amount", 0), e.get("absorbed", 0), ACT.get(e.get("sourceID"), {}).get("name", "?"), ent(e.get("sourceID")), (e.get("sourceID"), e.get("sourceInstance") or 0), None, e.get("unmitigatedAmount", 0), HT.get(e.get("hitType"), "hit"), None, 0, ""))
    for e in r.events("Healing", "Friendlies", check=False):
        t = e.get("targetID"); s = own.get(e.get("sourceID"), e.get("sourceID"))
        if ok(e) and t in who:
            P["heal" if e.get("type") == "heal" else "absorb"].append((f(e), who[t], who.get(s, "?"), e.get("amount", 0), e.get("overheal", 0), e.get("abilityGameID"), e.get("absorbed", 0)))
    for e in r.events("Casts", "Friendlies", check=False):
        if ok(e) and e.get("sourceID") in who:
            if e.get("type") == "cast": P["casts"].append((f(e), who[e["sourceID"]], e.get("abilityGameID"), ent(e.get("targetID")), None, None))
            for c in e.get("classResources") or []:
                if c.get("type") == 0 and c.get("max"): P["mana"].append((f(e), who[e["sourceID"]], 100 * c["amount"] / c["max"]))
    for e in r.events("Casts", "Enemies", check=False):
        if ok(e): P["enemy"].append((f(e), "enemy_cast" if e.get("type") == "cast" else "enemy_cast_begin" if e.get("type") == "begincast" else e.get("type"), ent(e.get("sourceID")), (e.get("sourceID"), e.get("sourceInstance") or 0), e.get("abilityGameID"), e))
    for e in r.events("Deaths", "Friendlies", check=False):
        if ok(e) and e.get("targetID") in who: P["deaths"].append((f(e), who[e["targetID"]], {}))
    try:
        for e in r.events("Interrupts", "Friendlies", check=False):
            if ok(e): P["interrupt"].append((f(e), who.get(e.get("sourceID"), "?"), e.get("abilityGameID"), e.get("extraAbilityGameID")))
    except Exception as x: print("Interrupts", x, file=sys.stderr)
    P["abil"] = {i: (a.get("name") if isinstance(a, dict) else a) for i, a in ABIL.items()}
    return dict(P)

def cached(path, make):
    if os.path.exists(path): return pickle.load(open(path, "rb"))
    v = make(); pickle.dump(v, open(path, "wb")); return v
def med(v):
    v = sorted(v); n = len(v); return None if not n else v[n // 2] if n % 2 else (v[n // 2 - 1] + v[n // 2]) / 2
