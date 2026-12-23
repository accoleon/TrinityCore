from plib import *
L=lib(None,'tree'); J=pickle.load(open('/tmp/rb/q/joins.pkl','rb'))
def row(s,t):
    ds=F['DEC'][s]; return min(ds,key=lambda x:abs(x[0]-t))[1]
if __name__=='__main__':
    # check of the replay: the rows' own chance against ours for gathers without a patrol
    er=[]
    for s in F['DEC']:
        lv=F['LV'][s]
        for t,d in F['DEC'][s]:
            if d['beside'] or d['patrols'] or not d['route_pulls']: continue
            ps=[x.split('.') for x in d['route_pulls'].split(',')]
            if any(p[1]!='0' for p in ps) or any(int(p[0]) not in ROUTE['blood'] for p in ps): continue
            tg=[]
            for i,p in enumerate(ps):
                for x in ROUTE['blood'][int(p[0])]:
                    if x in ENT: tg.append(T(lv,ENT[x],0,0,None,i+1))
            if len(tg)!=d['chosen']: continue
            r=project(L,s,d,tg,d['proj_draw_s'],lust=d['lust']); er.append((d['proj_death_chance'],r['x'],d['proj_kill_s'],r['kill'],s,round(t),d['route_pulls']))
    for e in er: print('%.2f %.2f  %.0f %.0f %s %d %s'%e)
