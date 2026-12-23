# /// script
# requires-python = "<3.13"
# dependencies = ["rapidocr-onnxruntime","onnxruntime-gpu[cuda,cudnn]==1.22.0","numpy","opencv-python-headless"]
# [tool.uv]
# override-dependencies = ["onnxruntime; sys_platform == 'never'"]
# ///
# label.py <vid>=<crystal position 1|2|3|x,y> ... : kind of every "+Hunt Progress" and the crystal's red value over time
import sys,re,json,subprocess,numpy as np,cv2; sys.path.insert(0,'/tmp/i1378j-w/tools')
cv2.setNumThreads(1)
import onnxruntime as ort
try: ort.preload_dlls()
except Exception: pass
from rapidocr_onnxruntime import RapidOCR
from tl import tl,load
o=RapidOCR(det_use_cuda=True,cls_use_cuda=True,rec_use_cuda=True,use_cls=False,intra_op_num_threads=2,inter_op_num_threads=1,det_limit_side_len=230,det_limit_type='min',text_score=0.4)
M='/home/accoleon/wowmidnight-runtime/evidence/i1378c/media/'
POS={'1':(960,813),'2':(1115,814),'3':(514,898)}
def grab(v,ss,t,vf,w,h):
    d=subprocess.run(['ffmpeg','-v','error','-ss',str(max(0,ss)),'-t',str(t),'-i',M+v+'.mp4','-vf',vf,'-f','rawvideo','-pix_fmt','bgr24','-'],stdout=subprocess.PIPE).stdout
    n=len(d)//(w*h*3); return np.frombuffer(d[:n*w*h*3],np.uint8).reshape(n,h,w,3)
for a in sys.argv[1:]:
    v,p=a.split('='); x,y=POS[p] if p in POS else map(int,p.split(','))
    c=grab(v,0,99999,f'fps=2,scale=1920:1080,crop=28:36:{x-14}:{y-18}',28,36).astype(int)
    red=(c[...,2]-c[...,:2].mean(-1)).mean((1,2)); ev,_=tl(v); fr={t:L for t,L in load(v)}
    out=[]
    for t,n,s in ev:
        if n!='PROG':
            if n in('AMB','FLEE','WQ','REVEAL','DEAD'): out.append([t,n,'',0,0])
            continue
        b=grab(v,t-1.7,2.4,'fps=2.5,scale=1920:1080,crop=960:330:480:640',960,330); tx=[]
        for f in b: tx+= [q[1] for q in (o(f.copy(),use_cls=False)[0] or [])]
        near=[s2 for d in (-1.5,-1,-.5,0,.5,1) for k,X,Y,s2,cc in fr.get(t+d,[]) if k=='c']
        T=' '.join(tx).lower(); N=' '.join(near).lower().replace(' ','')
        i=int(t*2); m=lambda a,b: float(np.median(red[max(0,a):max(1,b)])) if len(red[max(0,a):max(1,b)]) else -1
        if re.search(r'ripos',T): k='RIPOSTE'
        elif 'fallback' in N or 'fallback' in T: k='AMBUSH'
        elif re.search(r'disarm|attempting',T+N) and 'disarmed trap' not in T: k='TRAP'
        elif 'worldquestcomp' in N or 'destroy' in T: k='WQ'
        elif re.search(r'opening',T) or re.search(r'\dremnant|remnantof',N) or 'remnant' in T: k='REMNANT'
        else: k='?'
        out.append([t,'PROG',k,round(m(i-9,i-1)),round(m(i+3,i+10)),' '.join(tx)[:60] if k=='?' else ''])
    json.dump(dict(video=v,events=out,red=[round(float(r)) for r in red]),open(f'/tmp/i1378j-w/lab/{v}.json','w'))
    print('==',v,'|',' '.join(f"{e[0]:g}:{e[2] or e[1]}"+(f"[{e[3]}>{e[4]}]" if e[1]=='PROG' else '')+(f"({e[5]})" if len(e)>5 and e[5] else '') for e in out),flush=True)
