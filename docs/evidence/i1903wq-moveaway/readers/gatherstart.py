"""The second gather's first blow (s of the key's clock): the party's first damage on a creature that began its fight there."""
def start(c, k, inst, st):
    r = c.execute("""select min(d.t) from damage_done d where d.t between ? and ? and d.guid in (select guid from keystone_member where keystone_run=?) and d.target in (select unit from creature_combat
        where instance_id=? and begin_x between 4100 and 4240 and begin_y between -5210 and -5080 and begin_ms between ? and ?)""", (st, st + 240000, k, inst, st, st + 240000)).fetchone()[0]
    return r and (r - st) / 1000
