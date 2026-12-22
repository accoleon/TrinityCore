"""names.py - guid -> name of a run's bots: a deleted character's guid is given again after a restart, so the names in the run's own heal rows go before the bot table's"""
def of(con, run):
    out = dict(con.execute('select guid,name from bot'))
    for n, g in con.execute("select distinct json_extract(payload,'$.target'), json_extract(payload,'$.target_guid') from event where run_id=? and feature='heal' and type='done'", (run,)):
        if g and g.startswith('Player-') and n: out[int(g.split('-')[2], 16)] = n
    return out
