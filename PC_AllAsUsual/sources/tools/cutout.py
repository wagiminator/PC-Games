"""Cuts the painted sheets into sprites: flat magenta goes, the ink outline keeps its soft edge. python3 tools/cutout.py  (img/ -> data/img/)"""
import os,json,cv2,numpy as np,scipy.ndimage as nd
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=R+'/data/img/'
def key(im):
    b,g,r=[im[...,i].astype(np.float32) for i in range(3)]; m=np.minimum(r,b)-g                         # how magenta a pixel is
    a=1-np.clip((m-40)/170,0,1); hard=m>205; a[hard]=0
    # spots inside that only look pink (slippers, book) are not background: keep what does not touch the backdrop
    back=m>125; L,n=nd.label(back); sz=nd.sum(back,L,range(1,n+1)); keep=np.isin(L,[i+1 for i,s in enumerate(sz) if s>2]); near=nd.binary_dilation(keep,iterations=4); a=np.where(near,a,1)
    # take the backdrop out of the half transparent rim
    out=im.astype(np.float32).copy(); k=np.clip(a,.05,1)[...,None]; bg=np.array([255,0,255],np.float32); rim=(a<1)[...,None]; out=np.where(rim,np.clip((out-(1-k)*bg)/k,0,255),out)
    spill=near&(a>0); m2=np.minimum(out[...,2],out[...,0])-out[...,1]; cut=np.where(spill,np.maximum(0,m2),0); out[...,0]-=cut; out[...,2]-=cut
    return np.dstack([out,a*255]).clip(0,255).astype(np.uint8)
def pieces(im,gap=14,least=6000):
    a=im[...,3]>40; L,n=nd.label(nd.binary_dilation(a,iterations=gap)); r=[]
    for i,s in enumerate(nd.find_objects(L),1):
        m=(L==i)&a
        if m.sum()<least: continue
        y,x=np.where(m); r.append((x.min(),y.min(),x.max()+1,y.max()+1,i))
    return r,L
def rows(r,n):                                                          # reading order: n rows from top to bottom, each from left to right
    r=sorted(r,key=lambda q:(q[1]+q[3])/2); k=len(r)//n; return [q for i in range(n) for q in sorted(r[i*k:(i+1)*k])]
def save(name,im,L,q,h):
    if name[:2] in('t_','la') and name!='lamp1': im=im.copy(); v=im.astype(int); m=np.minimum(v[...,0],v[...,2])-v[...,1]; b=m>55; im[...,0]=np.where(b,v[...,1]+20,v[...,0]); im[...,2]=np.where(b,v[...,1]+20,v[...,2])
    x0,y0,x1,y1,i=q; p=6; x0,y0=max(0,x0-p),max(0,y0-p); c=im[y0:y1+p,x0:x1+p].copy(); m=L[y0:y1+p,x0:x1+p]==i; c[~m]=0
    k=min(1,h/(y1-y0)); f=c.astype(np.float32); f[...,:3]*=f[...,3:]/255
    if k<1: f=cv2.resize(f,None,fx=k,fy=k,interpolation=cv2.INTER_AREA)
    al=f[...,3:]; f[...,:3]=np.where(al>0,f[...,:3]*255/np.maximum(al,1),0); cv2.imwrite(O+name+'.png',f.clip(0,255).astype(np.uint8)); return f.shape[1],f.shape[0]
os.makedirs(O,exist_ok=True); info={}
for sheet,n,h,names in (('lady',1,1100,'lady_read lady_left - lady_nap'),('lady2',1,1100,'lady_walk - lady_chair lady_scream'),('thief',1,460,'t_sly t_panic t_glee t_whistle hand fist'),('tall',1,1000,'clock clock1 clock2 lamp lamp1 lamp2'),('val',2,560,'portrait vase gram bust candle egg'),('s1',2,560,'portrait1 portrait2 vase1 vase2 gram1 gram2'),('s2',2,560,'bust1 bust2 candle1 candle2 egg1 egg2')):
    im=key(cv2.imread(R+f'/img/{sheet}.png')); r,L=pieces(im); r=rows(r,n); names=names.split(); print(sheet,len(r),'pieces'); assert len(r)==len(names),[q[:4] for q in r]
    for q,m in zip(r,names):
        if m!='-': info[m]=save(m,im,L,q,h)
for p in ('room','title','caught','away','away_cap','away_mus','away_art'):
    if os.path.exists(R+f'/img/{p}.png'): im=cv2.imread(R+f'/img/{p}.png'); cv2.imwrite(O+p+'.jpg',cv2.resize(im,(2560,1440),interpolation=cv2.INTER_AREA),[cv2.IMWRITE_JPEG_QUALITY,90])
print(info)
