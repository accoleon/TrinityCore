"""The intervals of a debuff on a player, and whether one holds at a time."""
def ivs(ev,spell,pid,end):
    out=[];on=None
    for e in ev:
        if e["abilityGameID"]!=spell or e.get("targetID")!=pid: continue
        if e["type"]=="applydebuff": on=e["timestamp"] if on is None else on
        elif e["type"]=="removedebuff": out.append((on if on is not None else 0,e["timestamp"])); on=None
    if on is not None: out.append((on,end))
    return out
at=lambda iv,t:any(x<=t<=y for x,y in iv)
