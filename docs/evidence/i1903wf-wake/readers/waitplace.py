"""waitplace.py ARCHIVE: where each ridge party waits for Sentinel of Winter at (4587.1, -5213.5): each member's yards from him as he comes into combat and 3 s before, Arcane Surge 365350 casts of the 30 s before with the mage's
yards, and in the whole archive the creatures woken by a player's Arcane Phoenix."""
from common import *
unit = {i: n for i, n in c.execute("select id,name from unit")}
for k, v in KEYS.items():
    b = c.execute("select min(b.begin_ms) from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.name='Sentinel of Winter' and b.begin_ms>=?", (v[1], v[2], v[3])).fetchone()[0]
    if v[0][-1] < 'h' or not b: continue
    def yd(g, t):
        p = c.execute("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1", (v[1], g, t)).fetchone(); return round(math.dist(p, (4587.1, -5213.5)), 1) if p else None
    s = [(round((t - b) / 1000, 1), yd(g, t)) for t, g, p in rows(k, "cooldown", "cast", b - 30000, b + 100) if p.get("spell") == 365350]
    print(v[0], "3 s before", {who(g): yd(g, b - 3000) for g in guids(k)}, "| Arcane Surge", s)
print("woken by a phoenix", [(unit.get(u), n) for u, n in c.execute("select b.unit,count(*) from creature_woken w join creature_combat b on b.id=w.combat join unit e on e.id=w.enemy where w.how='notice' and e.name='Arcane Phoenix' group by b.unit")])
