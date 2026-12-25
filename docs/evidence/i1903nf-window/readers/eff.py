_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
O=m.Ours("/tmp/nf/win.sqlite"); P=O.parties(20,{"aj"})[0]; S=P.start
for t,ty,x,y,p in O.q("select t,type,x,y,payload from event_row where t between ? and ? and guid in ("+",".join(map(str,P.members))+") and (payload like '%245567%' or payload like '%Effigy%') order by t",S+40000,S+47000): print(round((t-S)/1000,1),ty,x and round(x),y and round(y),p[:330])
