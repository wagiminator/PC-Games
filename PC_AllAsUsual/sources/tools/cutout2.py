"""The other houses: sheets with a fixed grid. Every loose bit (a flying cap, motion lines) belongs to the cell its centre lies in. python3 tools/cutout2.py"""
import os,sys,cv2,numpy as np,scipy.ndimage as nd
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'cutout.py')).read().split('os.makedirs(O')[0]; exec(src)
def halo(im):                                                           # light painted onto the backdrop turns pink: away with it
    v=im.astype(int); m=np.minimum(v[...,0],v[...,2])-v[...,1]; warm=(v[...,2]>150)&(m>14); L,n=nd.label(nd.binary_opening(warm,iterations=2)); sz=nd.sum(np.ones_like(L),L,range(1,n+1)); big=np.isin(L,[i+1 for i,s in enumerate(sz) if s>1500]); im=im.copy(); im[big]=(255,0,255); return im
def grid(sheet,cols,rows,names,h,glow=False):
    raw=cv2.imread(R+f'/img/{sheet}.png'); im=key(halo(raw) if glow else raw); a=im[...,3]>40; L,n=nd.label(nd.binary_dilation(a,iterations=3)); H,W=a.shape; owner=np.zeros(n+1,int)
    com=nd.center_of_mass(a,L,range(1,n+1)); area=nd.sum(a,L,range(1,n+1))
    ox=[]                                                              # the big pieces say where the columns are
    for i,(c,s) in enumerate(zip(com,area),1): owner[i]=0 if s<25 else 1+int(c[1]*cols//W)+cols*int(c[0]*rows//H)
    M=owner[L]
    for k,nm in enumerate(names.split(),1):
        m=(M==k)&a
        if nm=='-' : continue
        y,x=np.where(m); assert len(y)>4000,(sheet,nm,len(y)); print(nm,save(nm,im,np.where(m,k,0),(x.min(),y.min(),x.max()+1,y.max()+1,k),h),end=' ')
    print()
T=lambda p,s: ' '.join(f'{p}{i}{j}' for i in s for j in range(3))
for p in ('cap','mus','art'):
    grid(p+'_t',6,1,T(p,(0,7)),1000,p=='cap'); grid(p+'_a',3,3,T(p,(1,2,3)),480); grid(p+'_b',3,3,T(p,(4,5,6)),480)
grid('cap',4,2,'cap_read cap_left cap_nap cap_scream cap_walk cap_chair cap_bird cap_squawk',1000)
grid('mus',3,2,'mus_read mus_left mus_nap mus_scream mus_walk mus_chair',1000)
grid('art',3,2,'art_read art_left art_nap art_scream art_walk art_chair',1000)
grid('den',4,2,'w_sly w_shock w_laugh w_hand w_fist d_read d_left d_woe',900)
for p in ('room_cap','room_mus','room_art','room_den','revenge'):
    im=cv2.imread(R+f'/img/{p}.png'); cv2.imwrite(O+p+'.jpg',cv2.resize(im,(2560,1440),interpolation=cv2.INTER_AREA),[cv2.IMWRITE_JPEG_QUALITY,90])
# steam and lantern light still carry the backdrop: make them white and warm
for n,bgr in (('cap_walk',(250,250,250)),('art_walk',(250,250,250)),('cap70',(150,225,255)),('cap71',(150,225,255)),('cap72',(150,225,255))):
    im=cv2.imread(O+n+'.png',-1); v=im.astype(np.float32); m=np.minimum(v[...,0],v[...,2])-v[...,1]; k=np.clip((m-14)/30,0,1)[...,None]; lum=v[...,:3].max(-1,keepdims=True)/255; im[...,:3]=(v[...,:3]*(1-k)+np.array(bgr,np.float32)*lum*k).clip(0,255); cv2.imwrite(O+n+'.png',im)
# the arm brings its own sleeve: of the hand only glove and wrist stay
for n,x in (('hand',308),('fist',234),('w_hand',425),('w_fist',396)):
    im=cv2.imread(O+n+'.png',-1)
    if im.shape[1]>x+6: cv2.imwrite(O+n+'.png',im[:,:x])
# the painted glow beside the lantern and above the torch
im=cv2.imread(O+'cap70.png',-1); im[134:195,:80]=0; im[134:195,190:]=0; im[195:214,:67]=0; im[195:214,203:]=0; cv2.imwrite(O+'cap70.png',im)
im=cv2.imread(O+'cap71.png',-1); im[:41]=0; cv2.imwrite(O+'cap71.png',im)
# 256 well chosen colours are enough for flat ink drawings and take a third of the room
import subprocess,glob
subprocess.run(['pngquant','--force','--ext','.png','--speed','1','--quality','80-98','--skip-if-larger']+[f for f in glob.glob(O+'*.png')])
