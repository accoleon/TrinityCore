#!/usr/bin/env python3
"""The human's hands for item 1781: the client character presses its kick key on the casts the controller plans kicks on.

Usage: human_kick.py <slice> <bots-events.sqlite> --party N --key F8 [--spell 1286922] [--lead-ms 30] [--for SECS]
       [--log out.txt] [--puller NAME] [--caster-entry 261843]

Positioning (GM setup, outside the kick itself): out of a fight the character is put beside the run's puller
(`.appear <puller>`) every 2 s, so the run's human leash holds; in a fight (an order of the party in the last 3 s) it is
put beside the tank the controller's tank order holds on the caster (`--caster-entry`) every 5 s, so the kick is in reach.
With --soak, a soak order issued to the member a soak circle forms on (role `marked`) puts the character beside that
member: it walks into the circle after the plan, as a player answering the chat line would.

The client's key (a macro: `/targetexact <caster>` + `/cast <interrupt>`) is pressed through `./client.sh <slice> key`,
the same input a player gives. When to press is read from the controller's own kick orders of the human's party
(`Group.controller.order`, kind=kick, state issued): a predicted order (no cast instance yet) is pressed at its
predicted cast start (`t + due_in_ms + lead`), a bound one (the cast is open) at once. Nothing is written to the
server; every press and the order it answered are printed (and appended to --log).
"""
import argparse
import json
import sqlite3
import subprocess
import threading
import time


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("slice")
    ap.add_argument("db")
    ap.add_argument("--party", type=int, required=True)
    ap.add_argument("--key", default="F8")
    ap.add_argument("--spell", type=int, default=1286922)
    ap.add_argument("--lead-ms", type=int, default=30)
    ap.add_argument("--for", dest="secs", type=int, default=540)
    ap.add_argument("--log")
    ap.add_argument("--puller")
    ap.add_argument("--caster-entry", type=int, default=261843)
    ap.add_argument("--soak", action="store_true")
    a = ap.parse_args()

    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    last = con.execute("select coalesce(max(id),0) from event").fetchone()[0]
    pending = {}          # cast key -> press time (epoch ms)
    pressed = set()
    soaked = set()
    out = open(a.log, "a") if a.log else None

    def note(line):
        print(line, flush=True)
        if out:
            out.write(line + "\n")
            out.flush()

    end = time.time() + a.secs
    state = {"last_order_ms": 0, "iku_tank": None}

    def place(name):
        r = subprocess.run(["./client.sh", a.slice, "type", f".appear {name}"], capture_output=True, text=True)
        note(f"appear {name} at {int(time.time() * 1000)} -> {r.returncode}")

    def positions():
        # Its own connection and cursor: a placement (a typed line, about a second) never delays a press.
        pcon = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
        seen = last
        while time.time() < end:
            for rid, t, p in pcon.execute(
                    "select id, t, payload from event where id > ? and subsystem='Group' and feature='controller' "
                    "and type='order' and json_extract(payload,'$.party')=?", (seen, a.party)).fetchall():
                seen = max(seen, rid)
                state["last_order_ms"] = max(state["last_order_ms"], t)
                j = json.loads(p)
                if j.get("kind") == "tank" and j.get("role") == "hold" and j.get("target_entry") == a.caster_entry \
                        and j.get("state") in ("issued", "accepted"):
                    state["iku_tank"] = j.get("bot")
            fighting = int(time.time() * 1000) - state["last_order_ms"] < 3000
            if fighting and state["iku_tank"]:
                place(state["iku_tank"])
                time.sleep(5)
            elif not fighting:
                place(a.puller)
                time.sleep(2)
            else:
                time.sleep(0.5)

    if a.puller:
        threading.Thread(target=positions, daemon=True).start()

    while time.time() < end:
        rows = con.execute(
            "select id, t, payload from event where id > ? and subsystem='Group' and feature='controller' and type='order' "
            "and json_extract(payload,'$.kind') in ('kick','soak') and json_extract(payload,'$.party')=?",
            (last, a.party)).fetchall()
        for rid, t, p in rows:
            last = max(last, rid)
            j = json.loads(p)
            if j.get("kind") == "soak":
                if a.soak and j.get("state") == "issued" and j.get("role") == "marked" and j.get("cast_id") not in soaked:
                    soaked.add(j.get("cast_id"))
                    note(f"soak {j.get('spell_name')} cast_id {j.get('cast_id')} on {j.get('bot')} land_in_ms {j.get('land_in_ms')}")
                    threading.Thread(target=place, args=(j.get("bot"),), daemon=True).start()
                continue
            if j.get("spell") != a.spell:
                continue
            if j.get("state") != "issued":
                continue
            due = int(j.get("due_in_ms", 0))
            cast = j.get("cast_id", 0)
            key = (j.get("caster_guid"), cast or f"pred-{t + due // 500}")
            at = t + max(due, 0) + a.lead_ms if not cast else t
            if key not in pressed:
                pending[key] = (at, j)
        now_ms = int(time.time() * 1000)
        for key, (at, j) in list(pending.items()):
            if now_ms >= at:
                del pending[key]
                pressed.add(key)
                r = subprocess.run(["./client.sh", a.slice, "key", a.key], capture_output=True, text=True)
                note(f"press {a.key} at {now_ms} (planned {at}, late {now_ms - at} ms) for order {j.get('order_id')} "
                     f"bot {j.get('bot')} cast_id {j.get('cast_id')} due_in_ms {j.get('due_in_ms')} -> {r.returncode}")
        time.sleep(0.03)


if __name__ == "__main__":
    main()
