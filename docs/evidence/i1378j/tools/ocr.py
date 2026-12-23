# /// script
# requires-python = "<3.13"
# dependencies = ["rapidocr-onnxruntime","onnxruntime-gpu[cuda,cudnn]==1.22.0","numpy","opencv-python-headless"]
# [tool.uv]
# override-dependencies = ["onnxruntime; sys_platform == 'never'"]
# ///
import sys,subprocess,json,os,numpy as np,time,cv2
cv2.setNumThreads(1)
import onnxruntime as ort
try: ort.preload_dlls()
except Exception as e: print(e)
from rapidocr_onnxruntime import RapidOCR
o=RapidOCR(det_use_cuda=True,cls_use_cuda=True,rec_use_cuda=True,use_cls=False,intra_op_num_threads=1,inter_op_num_threads=1,det_limit_side_len=620,det_limit_type='min',text_score=0.5)
M='/home/accoleon/wowmidnight-runtime/evidence/i1378c/media/'
FPS=2
for v in sys.argv[1:]:
    out=f'/tmp/i1378j-w/o2/{v}.jsonl'
    if os.path.exists(out): continue
    open(out,'w').close(); t0=time.time(); n=0
    cr=open(f'/tmp/i1378j-w/crop/{v}.bgr','wb')
    p=subprocess.Popen(['ffmpeg','-v','error','-threads','2','-hwaccel','cuda','-i',M+v+'.mp4','-vf',f'fps={FPS},scale=1920:1080','-f','rawvideo','-pix_fmt','bgr24','-'],stdout=subprocess.PIPE)
    with open(out,'w') as f:
        while True:
            d=p.stdout.read(1920*1080*3)
            if len(d)<1920*1080*3: break
            im=np.frombuffer(d,np.uint8).reshape(1080,1920,3)
            c=np.zeros((620,1540,3),np.uint8)
            c[0:620,0:960]=im[80:700,480:1440]
            c[0:270,970:1540]=im[735:1005,0:570]
            c[280:620,970:1350]=im[290:630,1530:1910]
            cr.write(cv2.resize(im,(960,540),interpolation=cv2.INTER_AREA)[360:460,380:580].tobytes())
            r,_=o(c,use_cls=False); L=[]
            for x in (r or []):
                X,Y=int(x[0][0][0]),int(x[0][0][1])
                k='c' if X<960 else ('m' if Y<275 else 'q')
                L.append([k,X,Y,x[1],round(float(x[2]),2)])
            f.write(json.dumps([n/FPS,L])+'\n'); n+=1
    print(v,n,round(time.time()-t0,1),flush=True)
