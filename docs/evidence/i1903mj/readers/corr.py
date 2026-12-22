"""corr.py PICKLES: part 3's rows. Per correction the events by party, by their deciding field, and example lines."""
import sys, json, collections as C, statistics as st
import mj, keys
L = list(mj.load(sys.argv[1])); tag = lambda P: f"{P['s']}+{P['lv']}"
def show(title, pick, by, keep=None, ex=2, note=""):
    """pick(feature, type, payload) -> bool; by(payload) -> key"""
    K = C.Counter(); T = C.Counter(); E = []; byk = {}
    for P in L:
        for e in P["ev"]:
            if pick(e[2], e[3], e[4]):
                k = str(by(e[4])); T[tag(P)] += 1; K[k] += 1
                byk.setdefault(k, []).append((tag(P), e))
    print(f"\n## {title}{' - ' + note if note else ''}\n   {sum(T.values())} rows; by party {dict(T)}\n   {dict(K.most_common(24))}")
    n = 0
    for k, v in sorted(byk.items(), key=lambda x: -len(x[1]))[:6]:
        for s, e in v[:1 if ex < 3 else ex]:
            d = {a: b for a, b in e[4].items() if a not in ("group", "instance_id", "party") and (not keep or a in keep)}
            print(f"   e.g. {s} {e[0]:.1f}s {(P0(s)['mem'].get(e[1]) or 'framework')} {e[2]}.{e[3]} {json.dumps(d)[:420]}"); n += 1
            if n >= 6: return
P0 = lambda s: next(P for P in L if tag(P) == s)
f = lambda a, b: (lambda x, y, d: x == a and y == b)
if __name__ == "__main__":
    show("battle_res_hold", f("controller", "battle_res_hold"), lambda d: (d.get("target_role"), d.get("reason")))
    show("battle resurrection orders", lambda x, y, d: y == "order" and d.get("kind") == "battle_res", lambda d: (d.get("target_role"), d.get("state"), d.get("reason")))
    show("resurrection_answer", f("death", "resurrection_answer"), lambda d: (d.get("what"), d.get("battle_res")))
    show("resurrection_waited", f("death", "resurrection_waited"), lambda d: d.get("loose"))
    show("after_tank", f("controller", "after_tank"), lambda d: d.get("task")); show("after_tank_end", f("controller", "after_tank_end"), lambda d: (d.get("why"), d.get("living")))
    show("after_tank_wipe", f("controller", "after_tank_wipe"), lambda d: d.get("living")); show("after_tank_cast", f("rotation", "after_tank_cast"), lambda d: (d.get("what"), d.get("spell"), d.get("raised")))
    show("wipe", lambda x, y, d: x == "wipe", lambda d: (d.get("result"), d.get("called")))
    show("loose_stop", f("controller", "loose_stop"), lambda d: (d.get("spell"), d.get("tank_lives")))
    show("stop_cast", f("rotation", "stop_cast"), lambda d: (d.get("spell"), d.get("loose"))); show("stop_dropped", lambda x, y, d: y == "stop_dropped", lambda d: (d.get("why"), d.get("loose")))
    show("kick_blocked", f("timeline", "kick_blocked"), lambda d: d.get("why"))
    show("passage", lambda x, y, d: x == "passage", lambda d: (d.get("passage"), d.get("result"), d.get("step"), d.get("means"), d.get("why")), ex=1)
    show("pull stand patrol", lambda x, y, d: x == "pull" and y == "stand" and "patrol" in str(d.get("result")), lambda d: (d.get("result"), d.get("spawn_id"), d.get("planned")))
    show("stand_plan", lambda x, y, d: x == "pull" and y == "chain" and d.get("result") == "stand_plan", lambda d: ("clear", d.get("clear")))
    show("patrol_pass", f("pull", "patrol_pass"), lambda d: (d.get("walk"), d.get("result"), d.get("patrols") or d.get("spawn_id")))
    show("shelter hold", f("shelter", "hold"), lambda d: ("tank" if d.get("tank") else "other", d.get("sheltered"), d.get("why")))
    show("threat_hold", f("target", "threat_hold"), lambda d: d.get("what"))
    show("assist held_spot", lambda x, y, d: y == "assist" and d.get("aided") == "held_spot", lambda d: d.get("entry")); show("assist chain_gather", lambda x, y, d: y == "assist" and d.get("aided") == "chain_gather", lambda d: d.get("entry"))
    show("set_aside", f("target", "set_aside"), lambda d: d.get("why"))
    show("external_wait", f("controller", "external_wait"), lambda d: (d.get("why"), d.get("need")))
    show("external orders", lambda x, y, d: y == "order" and d.get("kind") == "external", lambda d: (d.get("spell"), d.get("state"), d.get("reason")))
    show("Stoneform 20594 / Shadowmeld 58984", lambda x, y, d: str(d.get("spell")) in ("20594", "58984") and (x, y) != ("rotation", "cast"), lambda d: (d.get("spell"), d.get("result"), d.get("state")))
    show("capacity decide", lambda x, y, d: y == "capacity" and d.get("result") == "decide", lambda d: (d.get("reason"), "forced" if d.get("forced") else "chosen"), keep=("route_pulls", "chosen", "proj_death_chance", "refused", "reason", "tank_spec", "healer_spec", "proj_draw_s"))
    show("capacity outcome", lambda x, y, d: y == "capacity" and d.get("result") == "outcome", lambda d: d.get("outcome"))
    show("party_spikes / spikes-", lambda x, y, d: x == "pull" and ("party_spikes" in json.dumps(d) or "spikes-" in json.dumps(d)), lambda d: (d.get("result"), d.get("why") or d.get("reason")))
    show("way round", lambda x, y, d: x == "way" and y == "round", lambda d: d.get("result"))
    show("move_ability", f("encounter", "move_ability"), lambda d: (d.get("why"), d.get("result"), d.get("spell")))
    show("knockback", lambda x, y, d: x == "knockback" and y == "started", lambda d: d.get("spell"))
    show("block_plan", lambda x, y, d: y == "hazard" and str(d.get("what")).startswith("block"), lambda d: d.get("what"))
    show("hazard rows", f("avoid", "hazard"), lambda d: d.get("what")); show("strike_landed inside", lambda x, y, d: y == "hazard" and d.get("what") == "strike_landed" and (d.get("edge_yd") or 0) < 0, lambda d: (d.get("spell_id"), "held" if d.get("held") else "free>=1.5s" if (d.get("free_ms") or 0) >= 1500 else "free<1.5s"))
    show("tag_redirect", lambda x, y, d: y == "chain" and d.get("result") == "tag_redirect", lambda d: d.get("spell"))
    show("defensive_hit", f("controller", "defensive_hit"), lambda d: (d.get("driver_spell"), "died" if d.get("died") else "lived", "covered" if d.get("covered") else "none" if d.get("no_defensive") else "uncovered"))
    show("Slayer's Strike", lambda x, y, d: (x, y) == ("damage", "done") and d.get("spell") in (1269391, 445579, 1300670), lambda d: d.get("spell"))
    show("reflected", lambda x, y, d: (x, y) == ("damage", "done") and d.get("reflected"), lambda d: (d.get("spell"), d.get("target_entry")))
    show("open_refused / let_go / straggler_left / member_to_puller", lambda x, y, d: x == "pull" and d.get("result") in ("open_refused", "let_go", "straggler_left", "member_to_puller"), lambda d: (d.get("result"), d.get("spell"), d.get("held")))
