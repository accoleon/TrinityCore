"""st0.py SET -> seconds from the key to the stand (pull.chain stand row, else the first damage) per party"""
import pickle,sys
o={}
for k in pickle.load(open(sys.argv[1]+'.pkl','rb')).values():
    f=next((r[0] for r in k['rows'] if r[2]=='damage.done' and r[5].get('target_entry') and r[0]>0),None)
    s=next((r[0] for r in k['rows'] if r[2]=='pull.chain' and r[5].get('result')=='stand'),None)
    print(k['name'],f,s, sorted({r[5].get('result') for r in k['rows'] if r[2]=='pull.chain' and r[0]<60 and r[5].get('result')}),file=sys.stderr)
    if f: o[k['name']]=round(s if s and len(sys.argv)<3 else f,1)
print(repr(o))
