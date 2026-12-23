# /// script
# requires-python = "<3.13"
# dependencies = ["rapidocr-onnxruntime","onnxruntime","numpy","opencv-python-headless"]
# ///
# distance and time between consecutive events, from the coordinates at the lower left of the screen
import sys,re,json,subprocess,numpy as np; sys.path.insert(0,'/tmp/i1378j-w/tools')
from collections import Counter
from fit import seq
from rapidocr_onnxruntime import RapidOCR
o=RapidOCR(use_cls=False,det_limit_side_len=100,det_limit_type='min')
S={'eversong':(94.15,62.77),"zul'aman":(89.5,59.67),'harandar':(75.73,50.48),'voidstorm':(101.73,67.81)}
M='/home/accoleon/wowmidnight-runtime/evidence/i1378c/media/'
dist=[];rr=[]
for v in 'vB6AzctJkb8 zC-Cxi2sOV4 BeLiO4O8hgk L4lpSMeYGXw BoFIVNdc27o cqpeHhnPWYQ tQ81aPizGNQ ax1xdtkFD6s zsOOXL5bX6E pV6XzuOqcTE Skkn3CgIGlc VZ9GGxhiNu0 qI83R86KtH8 eht4Z8fQ00Y'.split():
    raw=open(f'/tmp/i1378j-w/o2/{v}.jsonl').read().lower().replace(' ','')
    z=max(S,key=lambda k:raw.count(k.replace(' ',''))) ; ev,st,rev=seq(v); pos=[]
    for t,k,s in ev:
        d=subprocess.run(['ffmpeg','-v','error','-ss',str(t),'-i',M+v+'.mp4','-frames:v','1','-vf','scale=1920:1080,crop=160:40:0:1040,scale=640:160','-f','rawvideo','-pix_fmt','bgr24','-'],stdout=subprocess.PIPE).stdout
        T=' '.join(q[1] for q in (o(np.frombuffer(d,np.uint8).reshape(160,640,3).copy(),use_cls=False)[0] or []))
        m=re.search(r'(\d\d?\.\d\d)\D+(\d\d?\.\d\d)',T); pos.append((float(m[1]),float(m[2])) if m else None)
    ds=[]
    for a,b,p,q in zip(ev,ev[1:],pos,pos[1:]):
        if p and q:
            d=np.hypot((p[0]-q[0])*S[z][0],(p[1]-q[1])*S[z][1]); ds.append(round(float(d)))
            (rr if b[1]=='R' else dist).append((a[1]+b[1],round(float(d)),b[0]-a[0]))
    print(v,z,ds,flush=True)
t=np.array([d for k,d,g in dist if k[1]=='T']); print('to a trap: yd quartiles',np.percentile(t,[10,25,50,75,90]).round(),'n',len(t)); print('to a remnant',Counter((k,'same spot' if d<=12 else 'away') for k,d,g in rr)); 
