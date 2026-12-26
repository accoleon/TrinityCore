"""deaths.py DB: every member that fell to 0 health: the key's second, the last blow, and which of its longer defensives had not been used for their recovery."""
import json, sqlite3, sys
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
DEF = {250: {48707: ('Anti-Magic Shell', 60), 48792: ('Icebound Fortitude', 120), 55233: ('Vampiric Blood', 90)}, 65: {642: ('Divine Shield', 300), 498: ('Divine Protection', 60), 6940: ('Blessing of Sacrifice', 120), 1022: ('Blessing of Protection', 300), 633: ('Lay on Hands', 600)},
       71: {118038: ('Die by the Sword', 120), 97462: ('Rallying Cry', 180)}, 262: {108271: ('Astral Shift', 120)}, 62: {45438: ('Ice Block', 240), 235450: ('Prismatic Barrier', 25), 55342: ('Mirror Image', 120), 342245: ('Alter Time', 60)}, 266: {104773: ('Unending Resolve', 180), 108416: ('Dark Pact', 60)},
       268: {115203: ('Fortifying Brew', 360), 1241059: ('Celestial Infusion', 45)}, 261: {31224: ('Cloak of Shadows', 120), 5277: ('Evasion', 120), 185311: ('Crimson Vial', 30)}}
for k, i, s0, party in d.execute('select id,instance_id,started_ms,party from keystone_run').fetchall():
    for g, n, sp in d.execute('select guid,name,spec from keystone_member where keystone_run=?', (k,)).fetchall():
        prev = 1
        for t, hp in d.execute('select t,hp from member_sample where guid=? and t>=? order by t', (g, s0)).fetchall():
            if hp == 0 and prev:
                b = d.execute('select u.name,x.spell,x.kind,x.health_removed from damage_taken x left join unit u on u.id=x.source where x.guid=? and x.t between ? and ? and x.health_removed>0 order by x.t desc limit 1', (g, t - 4000, t + 500)).fetchone()
                used = {}
                for ct, p in d.execute("select t,payload from event_row where guid=? and t between ? and ? and type in ('cast_verified','cast_unverified','cast')", (g, s0, t)): 
                    q = json.loads(p).get('spell'); used[q] = ct
                print(n, f'second {(t - s0) / 1000:.0f}', 'killer', b, 'ready', [v[0] for q, v in DEF[sp].items() if q not in used or t - used[q] >= v[1] * 1000] or 'nothing')
            prev = hp
