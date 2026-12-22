"""Readers shared by the i1903eu scripts: a cached Warcraft Logs fight and a party of a bots-events archive in one shape, from the
key start to The Hoardmonger's pull (ours: or the first wipe). Times are seconds from the key start.

Side.dmg    {spec: [(t, spell, amount, target, crit, pet entry)]}   on creatures, pets on their owner, absorbed included
Side.casts  {spec: [(t, spell)]}
Side.life   {target: (first hit, last hit, damage taken, entry)}   by the whole party: a creature counts as a living target between the two
"""
import importlib.machinery, importlib.util, os, pickle, sys
from collections import defaultdict
from pathlib import Path

ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
_l = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", _l)); sys.modules["mpc"] = mpc
_l.exec_module(mpc)
RT = mpc.runtime_root()
REFS = {"26582959": "+24", "27596246": "+25", "27681167": "+23", "27700909": "+22", "22980036": "+21", "24884139": "+19", "26135323": "+18"}
ARCH = {"dd5": "i1903dd/bots-events-final.sqlite.zst:5", "df2": "i1903df/bots-events-final.sqlite.zst:2", "df3": "i1903df/bots-events-final.sqlite.zst:3",
        "dg2": "i1903dg/bots-events-final.sqlite.zst:2", "dg3": "i1903dg/bots-events-final.sqlite.zst:3", "dg5": "i1903dg/bots-events-final.sqlite.zst:5",
        "dg6": "i1903dg/bots-events-final.sqlite.zst:6", "dj": "i1903dj/bots-events-final-w5.sqlite.zst:4,5,6,8,9"}
SPECS = ("Monk-Brewmaster", "Druid-Feral", "Warrior-Arms", "Rogue-Outlaw", "Shaman-Restoration")
HOARD = 241812
CACHE = Path(os.environ.get("EU_CACHE", "/tmp/eu-cache"))


class Side:
    pass


def _finish(s):
    life = {}
    for spec, rows in s.dmg.items():
        for t, sp, amt, tgt, crit, pet in rows:
            a = life.get(tgt)
            life[tgt] = (min(a[0], t), max(a[1], t), a[2] + amt, a[3]) if a else (t, t, amt, s.entry.get(tgt, 0))
    s.life = life
    return s


def ref(sel):
    p = CACHE / f"ref-{sel}.pkl"
    if p.exists():
        return pickle.loads(p.read_bytes())
    r = mpc.resolve_ref(sel, mpc.WclCache(RT / "cache" / "warcraftlogs"))
    pl = r.players(); actors, _ = r.master()
    s = Side(); s.label = f"{sel} {REFS.get(sel, '')}"; s.lo = 0.0
    dmg = mpc.ref_player_damage(r, 0, None)
    s.entry = {}
    for rows in dmg.values():
        for x in rows:
            s.entry[x[5]] = actors.get(int(x[5].split(".")[0]), {}).get("gameID", 0)
    first = [x[0] for rows in dmg.values() for x in rows if s.entry[x[5]] == HOARD]
    s.hi = min(first)
    s.dmg = {pl[a]["spec"]: [(x[0], x[1], x[2], x[5], x[4], x[3]) for x in rows if x[0] < s.hi] for a, rows in dmg.items()}
    s.casts = {pl[a]["spec"]: [(c[0], c[1]) for c in rows if c[0] < s.hi] for a, rows in mpc.ref_player_casts(r, 0, None, 100).items()}
    s.deaths = []
    _finish(s)
    CACHE.mkdir(exist_ok=True, parents=True); p.write_bytes(pickle.dumps(s))
    return s


def ours(key):
    p = CACHE / f"ours-{key}.pkl"
    if p.exists():
        return pickle.loads(p.read_bytes())
    o = mpc.Ours(str(RT / "evidence" / ARCH[key])); out = []
    for P in o.parties(24, None):
        s = Side(); s.label = P.label; s.lo = 0.0; s.start = P.start; s.run = P.run; s.group = P.group; s.path = str(o.path); s.guids = dict(P.members)
        hi = P.wipes[0] if P.wipes else P.last
        s.wiped = bool(P.wipes)
        s.entry, s.dmg, s.casts = {}, {}, {}
        boss = []
        for g, m in P.members.items():
            rows = [(t, d) for t, _, d in o.rows([g], "damage", "done", P.start, hi, P.run) if d.get("target_entry")]
            boss += [t for t, d in rows if d["target_entry"] == HOARD][:1]
            s.dmg[m["spec"]] = [((t - P.start) / 1000, d.get("spell") or 0, d.get("amount") or 0, d.get("target_guid", ""), bool(d.get("crit")), d.get("source_entry") or 0) for t, d in rows]
            for t, d in rows:
                s.entry[d.get("target_guid", "")] = d["target_entry"]
        if boss:
            hi = min(hi, min(boss)); s.wiped = False
        s.hi = (hi - P.start) / 1000
        for sp in s.dmg:
            s.dmg[sp] = [x for x in s.dmg[sp] if x[0] < s.hi]
        for g, m in P.members.items():
            s.casts[m["spec"]] = [((c[0] - (c[3].get("read_ms") or 0) - P.start) / 1000, c[1]) for c in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, hi, mpc.ALL_SOURCES))]
        s.deaths = [(g, (t - P.start) / 1000) for g, ts in P.deaths.items() for t in ts if t < hi]
        if any(s.dmg.values()):
            out.append(_finish(s))
    CACHE.mkdir(exist_ok=True, parents=True); p.write_bytes(pickle.dumps(out))
    return out


def alive_at(s):
    """{second: number of creatures between their first and last hit}, creatures hit for under 1 s (one-shot adds) left in."""
    n = defaultdict(int)
    for a, b, d, e in s.life.values():
        for k in range(int(a), int(b) + 1):
            n[k] += 1
    return n
