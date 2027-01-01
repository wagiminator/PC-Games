#!/usr/bin/env python3
"""Cuts the painted figures out of their plain backgrounds and scales the pictures for the game: python3 tools/cutout.py img data/img (needs numpy, scipy, opencv)."""
import sys,os; import numpy as np,cv2
from scipy import ndimage as nd
A,B=sys.argv[1:3]
def load(n): return cv2.cvtColor(cv2.imread(f'{A}/{n}.webp'),cv2.COLOR_BGR2RGB).astype(np.float32)/255
def key(im,col):                                                   # colour of the background -> straight colour and alpha
    r,g,b=im[...,0],im[...,1],im[...,2]
    k=np.minimum(r,b)-g if col=='m' else g-np.maximum(r,b)         # how much of the background shines through
    a=1-np.clip((k-.04)/.72,0,1); a=np.where(k>.70,0,a); bg=np.array([1,0,1] if col=='m' else [0,1,0],np.float32)
    c=(im-(1-a[...,None])*bg)/np.maximum(a[...,None],.05); c=np.clip(c,0,1)
    if col=='m': m=np.minimum(c[...,0],c[...,2]); over=np.clip(m-c[...,1]-.02,0,1)*(np.clip(k*8,0,1)); c[...,0]-=over; c[...,2]-=over
    else: c[...,1]=np.minimum(c[...,1],np.maximum(c[...,0],c[...,2]))
    edge=nd.minimum_filter(a,3); a=np.minimum(a,edge*.5+a*.5)
    return c,a
def crop(c,a,box=None,pad=4):
    if box is None: ys,xs=np.nonzero(a>.05); box=(xs.min()-pad,ys.min()-pad,xs.max()+pad+1,ys.max()+pad+1)
    x0,y0,x1,y1=[max(0,int(v)) for v in box]; return c[y0:y1,x0:x1],a[y0:y1,x0:x1],(x0,y0)
def save(n,c,a,w):
    p=np.dstack([c*a[...,None],a]); h=round(p.shape[0]*w/p.shape[1]); p=cv2.resize(p,(w,h),interpolation=cv2.INTER_AREA); a=p[...,3:]; c=np.where(a>.003,p[...,:3]/np.maximum(a,.003),0)
    o=(np.clip(np.dstack([c,a]),0,1)*255+.5).astype(np.uint8); cv2.imwrite(f'{B}/{n}.png',cv2.cvtColor(o,cv2.COLOR_RGBA2BGRA),[cv2.IMWRITE_PNG_COMPRESSION,9]); print(n,w,h,os.path.getsize(f'{B}/{n}.png')//1024,'KB')
def save2(n,c,a,w):                                               # large figures: the colours as JPEG, the shape as a grey PNG
    h=round(c.shape[0]*w/c.shape[1]); i=nd.distance_transform_edt(a<.9,return_distances=False,return_indices=True); c=c[i[0],i[1]]; c=cv2.resize(c,(w,h),interpolation=cv2.INTER_AREA); a=cv2.resize(a,(w,h),interpolation=cv2.INTER_AREA)
    cv2.imwrite(f'{B}/{n}.jpg',cv2.cvtColor((np.clip(c,0,1)*255+.5).astype(np.uint8),cv2.COLOR_RGB2BGR),[cv2.IMWRITE_JPEG_QUALITY,90]); cv2.imwrite(f'{B}/{n}_a.png',(np.clip(a,0,1)*255+.5).astype(np.uint8),[cv2.IMWRITE_PNG_COMPRESSION,9]); print(n,w,h,(os.path.getsize(f'{B}/{n}.jpg')+os.path.getsize(f'{B}/{n}_a.png'))//1024,'KB')
# the wanderer: body, leg, end of the scarf, head that looks back
c,a=key(load('walker'),'m'); L,n=nd.label(a>.3); S=nd.find_objects(L); big=sorted([(S[i][1].start,i+1) for i in range(n) if (L[S[i]]==i+1).sum()>4000]); print('parts',len(big))
K=.30                                                              # pixels of the game picture per pixel of the painting
for (x,i),name in zip(big,('w_body','w_leg','w_scarf','w_back')):
    m=nd.binary_dilation(L==i,iterations=5); q=a*m; cc,aa,o=crop(c,q); print(name,'at',o,cc.shape[1],cc.shape[0]); save(name,cc,aa,round(cc.shape[1]*K))
# the thumper: the hind pole, the hammer and the two poles in front; the hammer runs between them (coordinates of the painting at 900 wide)
c,a=key(load('thumper'),'m'); Q=c.shape[1]/900; poly=lambda P: cv2.fillPoly(np.zeros(a.shape,np.float32),[(np.array(P)*Q).astype(np.int32)],1)
left=a.copy(); left[:,int(530*Q):]=0; hind=poly([(287,346),(314,346),(330,420),(346,500),(354,620),(368,745),(310,745),(296,500),(284,380)]); ys,xs=np.nonzero(left>.05); box=(xs.min()-4,ys.min()-4,xs.max()+5,ys.max()+5); print('thumper box',[round(v/Q) for v in box])
hi=(np.clip(left*hind*1.9-.45,0,1)); lum=cv2.GaussianBlur((load('thumper')*[.3,.59,.11]).sum(-1).astype(np.float32),(0,0),1); bone=np.clip((np.arange(len(a))/Q-672)/14,0,1)[:,None,None]; tone=lum[...,None]*(np.array([1.02,.74,.56])*(1-bone)+np.array([1.30,1.12,.92])*bone); c=np.where((hind>0)[...,None],np.clip(tone,0,1),c).astype(np.float32)   # the hind pole was painted pale, as if far away
for n,q in (('th_back',hi),('th_front',left*(1-hind))): cc,aa,_=crop(c,q,box); save(n,cc,aa,330)
ham=a.copy(); ham[:,:int(530*Q)]=0; ham*=1-poly([(691,270),(800,270),(800,470),(700,470),(688,330)]); cc,aa,o=crop(c,ham); print('hammer',[round(v/Q) for v in (*o,cc.shape[1],cc.shape[0])]); save('th_hammer',cc,aa,round(330*cc.shape[1]/(box[2]-box[0])*.8))
# the listener from the front: open, half closed, closed; all three lie exactly on each other
P=[key(load(n),'g') for n in ('worm','wormh','wormc')]; un=np.max([p[1] for p in P],0); ys,xs=np.nonzero(un>.05); box=(xs.min()-4,ys.min()-4,xs.max()+5,un.shape[0]); print('worm box',box)
for (c,a),n in zip(P,('l_open','l_half','l_shut')): cc,aa,_=crop(c,a,box); save2(n,cc,aa,1000)
# what lies in front of somebody who stands in its throat: the near rim and the near petals (coordinates of the picture as it was saved, 1000 wide)
def front(n,behind,top):
    a=cv2.imread(f'{B}/{n}_a.png',0).astype(np.float32); m=np.ones_like(a); behind(m); m[:top]=0; m=cv2.GaussianBlur(m,(0,0),1.2); cv2.imwrite(f'{B}/{n}_f_a.png',(a*m+.5).astype(np.uint8),[cv2.IMWRITE_PNG_COMPRESSION,9])
front('l_open',lambda m: cv2.ellipse(m,(500,511),(203,173),0,0,360,0,-1),511)
E_=[(363,285),(363,330),(357,370),(348,405),(335,455),(318,490),(345,455),(380,412),(400,401),(415,413),(420,450),(423,500),(427,550),(425,577),(440,545),(465,485),(485,455),(500,448)]
front('l_half',lambda m: cv2.fillPoly(m,[np.array([(300,60)]+E_+[(1000-x,y) for x,y in E_[::-1]]+[(700,60)])],0),285)
c,a=key(load('goat'),'g'); cc,aa,o=crop(c,a); print('goat',o,cc.shape); save('goat',cc,aa,330)
# the listener on its way: the sand is a layer of its own, so that it can take the colour of every desert
im=load('swim'); c,a=key(im,'g'); lab=cv2.cvtColor(c,cv2.COLOR_RGB2LAB); H,W=a.shape; ys,xs=np.nonzero(a>.05); top=ys.min(); low=int(H*.905)
skin=(cv2.GaussianBlur(lab[...,1],(0,0),2)>9.5)&(a>.93); skin=nd.binary_opening(skin,iterations=3); L,n=nd.label(skin); size=nd.sum(skin,L,range(1,n+1)); skin=np.isin(L,[i+1 for i in np.argsort(size)[-3:]])   # its skin is much redder than the sand; three arches
skin=nd.binary_closing(np.pad(skin,40),iterations=26)[40:-40,40:-40]&(a>.9); skin=nd.binary_dilation(skin,iterations=4); body=cv2.GaussianBlur(skin.astype(np.float32),(0,0),1.6)
fade=np.clip((low-np.arange(H))/(H*.10),0,1)[:,None]; side=np.clip(np.minimum(np.arange(W),W-np.arange(W))/420,0,1)[None]**1.3; y0=top-4
cc,aa,_=crop(c,a*body,(0,y0,W,low)); save('swim',cc,aa,1100)
lum=(c*[.3,.59,.11]).sum(-1); lum=np.where(a<.9,np.maximum(lum,.86),lum); cc,aa,_=crop(np.dstack([lum]*3).astype(np.float32),a*fade*(1-body)*side,(0,y0,W,low)); save('swim_sand',cc,aa,1100)
# skies: the horizon stays at the bottom, the plain upper part goes
for i in range(4,8):
    p=cv2.imread(f'{A}/sky{i}.webp'); h=round(p.shape[1]*446/1340); y=p.shape[0]-h; cv2.imwrite(f'{B}/sky{i}.jpg',cv2.resize(p[y:],(2680,892),interpolation=cv2.INTER_AREA),[cv2.IMWRITE_JPEG_QUALITY,88]); print('sky',i,h)
cv2.imwrite(f'{B}/end3.jpg',cv2.resize(cv2.imread(f'{A}/end3.webp'),(1920,1080),interpolation=cv2.INTER_AREA),[cv2.IMWRITE_JPEG_QUALITY,88])
# afterwards: python3 tools/sandfront.py closes the wave of sand before the listener (swim_sand.png)
