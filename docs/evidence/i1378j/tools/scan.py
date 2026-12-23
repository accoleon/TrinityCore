# /// script
# requires-python = "<3.13"
# dependencies = ["rapidocr-onnxruntime","onnxruntime-gpu[cuda,cudnn]==1.22.0","numpy","opencv-python-headless"]
# [tool.uv]
# override-dependencies = ["onnxruntime; sys_platform == 'never'"]
# ///
# cast bars and currency toasts between the first event and the reveal, 2 per second; prints runs with no "+Hunt Progress" near
import sys,re,json,subprocess,numpy as np,cv2
cv2.setNumThreads(1)
import onnxruntime as ort
try: ort.preload_dlls()
except Exception: pass
from rapidocr_onnxruntime import RapidOCR
o=RapidOCR(det_use_cuda=True,cls_use_cuda=True,rec_use_cuda=True,use_cls=False,intra_op_num_threads=2,inter_op_num_threads=1,det_limit_side_len=200,det_limit_type='min',text_score=0.4)
M='/home/accoleon/wowmidnight-runtime/evidence/i1378c/media/'
for v in sys.argv[1:]:
    L=json.load(open(f'/tmp/i1378j-w/lab/{v}.json'))['events']; P=[e for e in L if e[1]=='PROG']
    if not P: print('==',v,'no event'); continue
    a=max(0,P[0][0]-40); b=next((e[0] for e in L if e[1]=='REVEAL'),P[-1][0]+15)
    p=subprocess.Popen(['ffmpeg','-v','error','-ss',str(a),'-t',str(b-a+1),'-i',M+v+'.mp4','-vf','fps=2,scale=1920:1080,crop=640:290:640:640','-f','rawvideo','-pix_fmt','bgr24','-'],stdout=subprocess.PIPE); i=0; runs=[]
    while True:
        d=p.stdout.read(640*290*3)
        if len(d)<640*290*3: break
        t=a+i/2; i+=1
        T=' '.join(q[1] for q in (o(np.frombuffer(d,np.uint8).reshape(290,640,3).copy(),use_cls=False)[0] or [])).lower().replace(' ','')
        for k,r in (('disarm',r'disarmtrap|attempting'),('opening',r'opening'),('riposte',r'ripos'),('destroy',r'destroying'),('empower',r'empoweran'),('toast',r'(\d+)remnantof')):
            m=re.search(r,T)
            if m:
                k2=k+(m[1] if k=='toast' else '')
                q=[x for x in runs if x[0]==k2 and t-x[2]<=1.1]
                if q: q[-1][2]=t
                else: runs.append([k2,t,t])
    miss=[r for r in runs if r[0]!='destroy' and not any(r[1]-2.5<=e[0]<=r[2]+3 for e in P)]
    json.dump(runs,open(f'/tmp/i1378j-w/lab/{v}.runs','w'))
    print('==',v,'events',len(P),'| runs without progress:',' '.join(f'{r[0]}@{r[1]:g}-{r[2]:g}' for r in miss),flush=True)
