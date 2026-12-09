import json, os, base64, hashlib, urllib.request, urllib.error, time
RAW = os.environ['WCL_RAW']
RO = os.environ.get('WCL_RO', '')
_tok = None
def token():
    global _tok
    if _tok: return _tok
    env = dict(l.strip().split('=',1) for l in open(os.path.expanduser('~/.config/wcl.env')) if '=' in l and not l.startswith('#'))
    cid, sec = env['WCL_ID'].strip('"\''), env['WCL_SECRET'].strip('"\'')
    req = urllib.request.Request('https://www.warcraftlogs.com/oauth/token', data=b'grant_type=client_credentials',
        headers={'Authorization': 'Basic ' + base64.b64encode(f'{cid}:{sec}'.encode()).decode()})
    _tok = json.load(urllib.request.urlopen(req))['access_token']
    return _tok
def q(query, variables=None):
    variables = variables or {}
    key = hashlib.sha256(json.dumps([query, variables], sort_keys=True).encode()).hexdigest()
    p = os.path.join(RAW, key + '.json')
    if os.path.exists(p): return json.load(open(p))
    for ro in filter(None, RO.split(':')):
        if os.path.exists(os.path.join(ro, key + '.json')): return json.load(open(os.path.join(ro, key + '.json')))
    body = json.dumps({'query': query, 'variables': variables}).encode()
    for attempt in range(60):
        r = urllib.request.Request('https://www.warcraftlogs.com/api/v2/client', data=body,
            headers={'Authorization': 'Bearer ' + token(), 'Content-Type': 'application/json'})
        try:
            d = json.load(urllib.request.urlopen(r)); break
        except urllib.error.HTTPError as e:
            if e.code == 429: print("  429, waiting", flush=True); time.sleep(120); continue
            raise
    if 'errors' in d and 'data' not in d or d.get('data') is None:
        raise RuntimeError(str(d.get('errors'))[:300])
    json.dump(d, open(p, 'w'))
    rl = (d.get('data') or {}).get('rateLimitData')
    if rl:
        print('  points', rl['pointsSpentThisHour'], 'reset in', rl['pointsResetIn'], flush=True)
        if rl['pointsSpentThisHour'] > rl['limitPerHour'] - 25:
            print('  waiting for the rate-limit reset', flush=True)
            time.sleep(rl['pointsResetIn'] + 20)
    return d
