"""slow.py FILE.sqlite...: each second-gather effigy that lived 14 s or longer: what each member did in its life: its damage to the effigy and to others by 2 s, its yards to the effigy and target orders."""
from hunger import *
def one(K,e):
    a,b=e[0],e[2] or e[0]+20;print(f"== {K['label']} effigy {a:.1f}-{b:.1f} s ({b-a:.1f}) max health {e[5]}")
    E=K['pos'].get(f'u{e[4]}') or K['pos'].get(e[4]) or [];p0=E[0] if E else None
    for g,(nm,sp,ro) in K['members'].items():
        s=[]
        for t in range(int(a),int(b)+1,2):
            x=sum(d[5] for d in K['dealt'] if d[1]==g and d[2]==e[4] and t<=d[0]<t+2)/1000;o=sum(d[5] for d in K['dealt'] if d[1]==g and d[2]!=e[4] and t<=d[0]<t+2)/1000
            p=near(K,g,t);y=f"{((p[1]-p0[1])**2+(p[2]-p0[2])**2)**.5:.0f}" if p and p0 else '?'
            s.append(f"{x:.0f}/{o:.0f}@{y}")
        print(f"   {str(SP.get(sp,sp)):>10}: "+' '.join(s))
    if 'ev' in K:
        for t,g,f,ty,d in K['ev']:
            if a-1<=t<=b and f in('controller','target') and ('245567' in json.dumps(d) ): print('     ',round(t,1),SP.get(K['members'].get(g,(0,0))[1],g),f,ty,json.dumps(d)[:330])
if __name__=='__main__':
    n=0
    for f in sys.argv[1:]:
        for K in keys(f):
            for e in extra(K)[0]:
                if e[0]>90 and e[2] and e[2]-e[0]>=14: one(K,e)
