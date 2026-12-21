"""Offline reader of the cached Warcraft Logs pages of report Rq8vjW6TXLaMwYPA fight 1 (the +24 Den of Nalorakk reference).

events(dataType, hostility) unions every cached unfiltered events page of that data type and hostility (pages with a
source/target/ability filter are unioned too: they are subsets), dedupes, and checks that one page covers the window.
"""
import glob, gzip, json, os, re

CACHE = "/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
INDEX = "/home/accoleon/wowmidnight-runtime/scratch/i1903-survival24/cache-index.txt"
CODE = "Rq8vjW6TXLaMwYPA"
FIGHT_START = 7389
PLAYERS = {1: "Brewmaster", 2: "Feral", 3: "Restoration", 4: "Arms", 5: "Outlaw"}


def page(h):
    return json.load(gzip.open(os.path.join(CACHE, h + ".json.gz"), "rt"))


def _index():
    out = []
    for line in open(INDEX):
        h = line.split()[0].replace(".json.gz", "")
        out.append(h)
    return out


_Q = {}


def queries():
    if not _Q:
        for h in _index():
            d = page(h)
            _Q[h] = d["query"]
    return _Q


def events(data_type, hostility=None, win=None, extra_ok=False):
    """win = (start_ms, end_ms) report time. Returns sorted deduped events in win."""
    got, covered = {}, False
    for h, q in queries().items():
        if "events(" not in q or f"dataType: {data_type}" not in q:
            continue
        if "filterExpression" in q and not extra_ok:
            continue
        hm = re.search(r"hostilityType: (\w+)", q)
        hq = hm.group(1) if hm else "Friendlies"
        if hostility and hq != hostility:
            continue
        sm = re.search(r"startTime: (\d+)", q)
        em = re.search(r"endTime: (\d+)", q)
        s = int(sm.group(1)) if sm else 0
        e = int(em.group(1)) if em else 10 ** 9
        d = page(h)["data"]["reportData"]["report"]["events"]
        nxt = d.get("nextPageTimestamp")
        filtered = re.search(r"(sourceID|targetID|abilityID):", q)
        if win and not filtered and s <= win[0] and (nxt or e) >= win[1]:
            covered = True
        for ev in d["data"]:
            if win and not (win[0] <= ev["timestamp"] <= win[1]):
                continue
            k = (ev["timestamp"], ev["type"], ev.get("sourceID"), ev.get("sourceInstance"), ev.get("targetID"),
                 ev.get("targetInstance"), ev.get("abilityGameID"), ev.get("amount"), ev.get("hitType"),
                 ev.get("attackerID"), ev.get("extraAbilityGameID"), ev.get("overheal"))
            if k not in got or len(ev) > len(got[k]):
                got[k] = ev
    return sorted(got.values(), key=lambda e: e["timestamp"]), covered


def master():
    actors, abilities = {}, {}
    for h, q in queries().items():
        if "masterData" in q and "actors" in q and "petOwner" in q and "gameID" in q:
            for a in page(h)["data"]["reportData"]["report"]["masterData"]["actors"]:
                actors[a["id"]] = a
        if "abilities" in q:
            for a in page(h)["data"]["reportData"]["report"]["masterData"]["abilities"]:
                abilities[a["gameID"]] = a["name"]
    return actors, abilities


def fight_s(ts):
    return (ts - FIGHT_START) / 1000
