"""short.py: shortens the output of full.py on standard input to the rows of a member's walks and hits."""
import sys,re,json
for l in sys.stdin:
    if not re.search(r' S | HIT|avoid| order .*(place|kick)| leg |owner|cast_ver|move_ab',l): continue
    m=re.match(r'( *-?\d+\.\d+) E (\S+) (\S+) (\{.*)',l)
    if not m: print(l.rstrip()[:120]); continue
    try: p=json.loads(m[4])
    except Exception: print(l[:200]); continue
    k=['what','state','kind','spell','spell_id','name','caller','owner','why','hazard_x','hazard_y','hazard_yd','radius','cast_left_ms','lands_in_ms','spot_x','spot_y','path_len','late','own_why','chosen','reason','asker','move_x','move_y']
    print(m[1],m[2],m[3],{a:(round(p[a],1) if isinstance(p[a],float) else p[a]) for a in k if p.get(a) not in (None,'',0,False)})
