import subprocess, re, os
_C = {}
def N(s):
    if s not in _C:
        try: 
            o = subprocess.run(["/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2", "get", "SpellName", "--id", str(s)], capture_output=True, text=True, timeout=30).stdout
            m = re.search(r'Name_lang"?\s*[:=|]\s*"?([^"\n|]+)', o); _C[s] = m[1].strip() if m else str(s)
        except Exception: _C[s] = str(s)
    return _C[s]
