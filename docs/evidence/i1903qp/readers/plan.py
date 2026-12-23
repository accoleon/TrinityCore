import pickle,collections
P=pickle.load(open('pulls.pkl','rb'))
BEL=(1234681,1235125)
N={'Braev':'Holy','Goug':'Elem','Gelv':'Arms','Teth':'Subt','Kedr':'Blood'}
def role(n):
    return next((v for k,v in N.items() if n and n.startswith(k)),n)
def f(d): return {k:(round(v,2) if isinstance(v,float) else v) for k,v in d.items() if k not in('instance','party','bot_guid')}
if __name__=='__main__':
    for p in P:
        print('=====',p['id'],p['enc']['result'])
        last=-99
        for t,n,fe,ty,d in p['ev']:
            if (fe,ty)==('controller','cooldown_plan'):
                print(f"{t:7.1f} PLAN",f(d).get('what'),d.get('spell'),role(d.get('bot')),'drv',d.get('driver'),'eta %.1f'%(d['eta_ms']/1000),'at %.0f'%(t+d['eta_ms']/1000),'w %.2f pr %.2f cov %.2f'%(d.get('weight',0)/1e6,d.get('projected',0)/1e6,d.get('cover',0)),d.get('reason'))
            if (fe,ty)==('damage','taken') and d.get('spell') in BEL and d.get('kind')!='periodic' and t-last>5: last=t; print(f"{t:7.1f} >>> BELLOW",d['spell'])
            if (fe,ty)==('controller','order') and d.get('kind')=='group_cooldown' and d.get('state') in ('fired',): print(f"{t:7.1f} GROUP CD fired",role(d['bot']),d['spell'],d.get('reason'),d.get('driver_spell'))
