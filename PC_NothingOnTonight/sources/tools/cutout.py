"""Cuts the painted sheets (strict grids on flat magenta) into sprites and the pictures into jpg. python3 tools/cutout.py (img/ -> data/img/)"""
import os,cv2,numpy as np,scipy.ndimage as nd,subprocess,glob
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=R+'/data/img/'
LEAFY=dict(grass=1.34,bush=1.12,tree=1.2)           # no pink left on leaves
def key(im):
    b,g,r=[im[...,i].astype(np.float32) for i in range(3)]; m=np.minimum(r,b)-g; a=1-np.clip((m-40)/170,0,1); a[m>205]=0
    back=m>125; L,n=nd.label(back); sz=nd.sum(back,L,range(1,n+1)); keep=np.isin(L,[i+1 for i,s in enumerate(sz) if s>2]); near=nd.binary_dilation(keep,iterations=4); a=np.where(near,a,1)
    out=im.astype(np.float32).copy(); k=np.clip(a,.05,1)[...,None]; bg=np.array([255,0,255],np.float32); rim=(a<1)[...,None]; out=np.where(rim,np.clip((out-(1-k)*bg)/k,0,255),out)
    spill=near&(a>0); m2=np.minimum(out[...,2],out[...,0])-out[...,1]; cut=np.where(spill,np.maximum(0,m2),0); out[...,0]-=cut; out[...,2]-=cut
    return np.dstack([out,a*255]).clip(0,255).astype(np.uint8)
def keyall(im):                                                # for plants and water: fine stalks mixed with the background, nothing purple in the picture
    f=im.astype(np.float32); m=np.minimum(f[...,2],f[...,0])-f[...,1]; a=1-np.clip((m-12)/190,0,1); k=np.clip(a,.12,1)[...,None]; out=np.clip((f-(1-k)*np.array([255,0,255],np.float32))/k,0,255)
    m2=np.maximum(0,np.minimum(out[...,2],out[...,0])-out[...,1]); out[...,0]-=m2; out[...,2]-=m2; a[a<.06]=0
    return np.dstack([out,a*255]).clip(0,255).astype(np.uint8)
def save(name,im,m,h):
    y,x=np.where(m); p=5; y0,y1,x0,x1=max(0,y.min()-p),y.max()+p,max(0,x.min()-p),x.max()+p; c=im[y0:y1,x0:x1].copy(); c[~nd.binary_dilation(m[y0:y1,x0:x1],iterations=3)]=0
    k=min(1,h/max(c.shape[:2])); f=c.astype(np.float32); f[...,:3]*=f[...,3:]/255
    if k<1: f=cv2.resize(f,None,fx=k,fy=k,interpolation=cv2.INTER_AREA)
    al=f[...,3:]
    if name in LEAFY: u=LEAFY[name]; f[...,2]=np.minimum(f[...,2],f[...,1]*u); f[...,0]=np.minimum(f[...,0],f[...,1]*.72)
    f[...,:3]=np.where(al>0,f[...,:3]*255/np.maximum(al,1),0); cv2.imwrite(O+name+'.png',f.clip(0,255).astype(np.uint8)); print(name,f.shape[1],f.shape[0],end='; ')
def grid(sheet,cols,rows,names,h,key=key):
    im=key(cv2.imread(R+f'/img/{sheet}.png')); a=im[...,3]>40; L,n=nd.label(nd.binary_dilation(a,iterations=3)); H,W=a.shape; com=nd.center_of_mass(a,L,range(1,n+1)); area=nd.sum(a,L,range(1,n+1)); own=np.zeros(n+1,int)
    for i,(c,s) in enumerate(zip(com,area),1): own[i]=0 if s<20 else 1+int(c[1]*cols//W)+cols*int(c[0]*rows//H)
    M=own[L]
    for k,nm in enumerate(names.split(),1): save(nm,im,(M==k)&a,h)
    print()
os.makedirs(O,exist_ok=True)
grid('pianos',4,3,'pi_graze pi_alert pi_run1 pi_run2 pi_hit up_stand up_run white toy1 toy2 pi_rear pi_sleep',560)
grid('crew',4,3,'tuba1 tuba2 harp acc1 acc2 bird1 bird2 nar_tree nar_fall mov_sneak mov_carry mov_hit',560,keyall)
grid('plants',3,2,'tree grass bush organ beetle mound',800,keyall)
grid('grannies',4,3,'g0 h0 o0 ice g1 h1 o1 rage knit ski ball brolly',560)
grid('weather',4,3,'pre pre_duck pre_bald pre_flat toupee crew uro0 uro1 s_sun s_snow s_bolt s_wind',560)
grid('hands',3,2,'hold slap cells eye wool teeth',760)
subprocess.run(['pngquant','--force','--ext','.png','--speed','1','--quality','80-98','--skip-if-larger']+glob.glob(O+'*.png'))
def jpg(name,w,h):
    im=cv2.resize(cv2.imread(R+f'/img/{name}.png'),(w,h),interpolation=cv2.INTER_AREA); cv2.imwrite(O+name+'.jpg',im,[cv2.IMWRITE_JPEG_QUALITY,88]); print(name,w,h)
jpg('steppe',5760,1440); jpg('studio',5760,1440); jpg('title',2560,1440)
save('bag',*(lambda k:(k,k[...,3]>40))(key(cv2.imread(R+'/img/bag.png'))),640); print()
def crack():                                                   # broken glass: bright is glass, black is nothing; fades towards the edge
    g=cv2.resize(cv2.imread(R+'/img/crack.png').astype(np.float32),(1100,1100),interpolation=cv2.INTER_AREA); l=g.max(2); y,x=np.mgrid[:1100,:1100]; r=np.hypot(x-549,y-554)/550; fade=np.clip((1-r)/.3,0,1); a=np.clip((l-16)/190,0,1)**.8*fade
    w=np.clip(g/np.maximum(l,1)[...,None]*255,0,255); cv2.imwrite(O+'crack.png',np.dstack([w,a*255]).clip(0,255).astype(np.uint8)); print('crack')
crack()
