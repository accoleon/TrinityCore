"""Shared loader: map-2444 spawns + per-entry Wowhead retail points (world xy) on fitted floors."""
import importlib.machinery, importlib.util, sys, csv, collections
p = "/home/accoleon/wowmidnight/tools/dungeon-recon/dungeon-recon"
spec = importlib.util.spec_from_loader("dr", importlib.machinery.SourceFileLoader("dr", p))
dr = importlib.util.module_from_spec(spec); spec.loader.exec_module(dr)
import numpy as np
LO, HI = 99000002, 99037263
def load(J):
    rows = list(csv.DictReader(open(J + "/spawns.raw"), delimiter="\t"))
    spawns = [dict(guid=int(r["guid"]), id=int(r["id"]), x=float(r["position_x"]), y=float(r["position_y"]),
                   z=float(r["position_z"]), name=r["name"], zone=int(r["zoneId"] or 0), area=int(r["areaId"] or 0)) for r in rows]
    ids = sorted({s["id"] for s in spawns})
    floors = dr.load_floors(ids, dr.DEFAULT_CACHE)
    asg = dr.uimap_assignments(2444, dr.DB2_DIR)
    by_id = collections.defaultdict(list)
    for s in spawns: by_id[s["id"]].append((s["x"], s["y"]))
    by_id = {k: np.array(v) for k, v in by_id.items()}
    recs = collections.defaultdict(lambda: {"ui": None, "pts": []})
    for cid, fl in floors.items():
        for f in fl:
            recs[f.key]["ui"] = f.uimap
            if cid in by_id: recs[f.key]["pts"] += [(cid, x, y) for x, y in f.coords]
    fits = {}
    for key, rec in recs.items():
        cands = [rec["ui"]] if rec["ui"] is not None else sorted(asg)
        best = None
        for ui in cands:
            if ui not in asg or not rec["pts"]: continue
            errs = []
            for cid, xp, yp in rec["pts"]:
                w = dr.to_world(asg[ui], xp, yp)
                if w: errs.append(float(np.min(np.hypot(by_id[cid][:, 0] - w[0], by_id[cid][:, 1] - w[1]))))
            if errs:
                sc = (-sum(e <= 5.0 for e in errs), float(np.median(errs)))
                if best is None or sc < best[0]: best = (sc, ui)
        fits[key] = None if best is None or best[0][0] == 0 else best[1]
    pts = {}
    for cid, fl in floors.items():
        out = []
        for f in fl:
            ui = fits.get(f.key)
            if ui:
                for x, y in f.coords:
                    w = dr.to_world(asg[ui], x, y)
                    if w: out.append(w)
        pts[cid] = np.array(out) if out else None
    tm = {int(r["entry"]): r for r in csv.DictReader(open(J + "/tmpl.raw"), delimiter="\t")}
    sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2"); import wowdb2
    fac = {int(r["ID"]): int(r.get("EnemyGroup") or 0) for r in wowdb2.open_table("FactionTemplate", directory=str(dr.DB2_DIR)).records}
    _at = {int(r["ID"]): r for r in wowdb2.open_table("AreaTable", directory=str(dr.DB2_DIR)).records}
    def top(a):
        while a in _at:
            par = int(_at[a].get("ParentAreaID") or 0)
            if not par or par not in _at or not int(_at[par].get("ParentAreaID") or 0): return a
            a = par
        return a
    for s in spawns: s["zone"] = s["zone"] or top(s["area"])
    areas = {k: r.get("ZoneName") or "" for k, r in _at.items()}
    def kind(cid):
        r = tm.get(cid)
        if not r: return "?"
        if r["type"] == "8": return "critter"
        return "hostile" if fac.get(int(r["faction"]), 0) & 1 else "not_hostile"
    return spawns, floors, pts, kind, areas
