def spec_stats(D, T=40):
    """D [(t from stand, spec, target, amount)] -> {spec or 'party': (M damage per second, mean distinct targets struck in 3 s)}"""
    out = {}
    for who in ('party', 'Brew', 'Resto', 'Feral', 'Arms', 'Outlaw'):
        v = [d for d in D if (who == 'party' or d[1] == who) and 0 <= d[0] < T]
        buckets = [len({d[2] for d in v if q <= d[0] < q + 3}) for q in range(0, int(T) - 2)]
        busy = [b for b in buckets if b]
        out[who] = (sum(d[3] for d in v) / T / 1e6, sum(busy) / len(busy) if busy else 0)
    return out
