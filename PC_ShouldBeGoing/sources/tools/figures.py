"""Cuts figures out of the sheets and the painted walks and brings every pose of a figure to the same size: the heads are compared. Used by cutout.py"""
import os,cv2,numpy as np,scipy.ndimage as nd
from PIL import Image,ImageSequence
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
def cut(sheet,rows,names,loose=(),solid=40):
    """figures wherever they stand on a sheet, at full size: the large parts are sorted into rows, every small part belongs to the nearest large one (loose: not to these)"""
    im=cv2.imread(R+f'/img/{sheet}.png',cv2.IMREAD_UNCHANGED); im[...,3][im[...,3]<14]=0; a=im[...,3]>solid; L,n=nd.label(nd.binary_dilation(a,iterations=2)); area=nd.sum(a,L,range(1,n+1)); ob=nd.find_objects(L); N=names.split(); F={}
    top=sorted(range(n),key=lambda i:-area[i])[:len(N)]; mid={i:(ob[i][1].start+ob[i][1].stop)/2 for i in top}; print(sheet,n,'parts, smallest figure',int(area[top[-1]]))
    line=sorted(top,key=lambda i:(ob[i][0].start+ob[i][0].stop)/2); order=[]
    for c in rows: order+=sorted(line[:c],key=lambda i:mid[i]); line=line[c:]
    own=np.zeros(n+1,int)
    for q,i in enumerate(order,1): own[i+1]=q
    for i in range(n):
        if area[i]<16 or i in top: continue
        y,x=(ob[i][0].start+ob[i][0].stop)/2,(ob[i][1].start+ob[i][1].stop)/2; gap=lambda j:np.hypot(max(ob[j][0].start-y,0,y-ob[j][0].stop),max(ob[j][1].start-x,0,x-ob[j][1].stop)); q=min(range(len(order)),key=lambda q:gap(order[q])); own[i+1]=0 if N[q] in loose else 1+q
    M=own[L]
    if solid>40: near=nd.distance_transform_edt(M==0,return_indices=True); M=M[near[1][0],near[1][1]]*(near[0]<50); a=im[...,3]>14; im[...,3]=(im[...,3]*np.clip(1-near[0]/46,0,1)**.7).astype(np.uint8)   # mist belongs to the figure next to it
    for q,nm in enumerate(N,1):
        m=(M==q)&a; y,x=np.where(m); p=10; y0,y1,x0,x1=max(0,y.min()-p),y.max()+p,max(0,x.min()-p),x.max()+p; c=im[y0:y1,x0:x1].copy(); c[~nd.binary_dilation(m[y0:y1,x0:x1],iterations=4)]=0; F[nm]=c
    return F
def frames(gif):
    """the pictures of a painted walk, only the figure itself; the hard edge of the format becomes a soft one"""
    G=[]
    for q in ImageSequence.Iterator(Image.open(R+f'/img/{gif}.gif')):
        q=np.array(q.convert('RGBA'))[...,[2,1,0,3]].copy(); L,c=nd.label(nd.binary_dilation(q[...,3]>60,iterations=3)); s=nd.sum(q[...,3]>60,L,range(1,c+1)); q[L!=1+np.argmax(s)]=0; G.append(q)
    return G
def flat(c,back=(74,122,74)): a=c[...,3:]/255.; return (c[...,:3]*a+np.array(back)*(1-a)).astype(np.uint8)
def head(c,part=.30):
    """the upper part of a figure, where the mass is"""
    a=c[...,3]>60; y=np.where(a.any(1))[0]; h=int((y[-1]-y[0])*part); b=a[y[0]:y[0]+h]; x=np.where(b.sum(0)>h*.18)[0]; return y[0],y[0]+h,x.min(),x.max()+1
def alike(ref,c,part=.30,mirror=False,lo=.80,hi=1.25):
    """how large c is compared with ref: the factor at which the head of ref is found best in c, and how well"""
    y0,y1,x0,x1=head(ref,part); T=ref[y0:y1,x0:x1]; c=c[:,::-1] if mirror else c; f=.5; C=cv2.resize(flat(c),None,fx=f,fy=f,interpolation=cv2.INTER_AREA).astype(np.float32); C=np.pad(C,((40,40),(40,40),(0,0)),constant_values=0); C[np.all(C==0,2)]=(74,122,74); best=(-1,1)
    C=C[:int(C.shape[0]*.72)]
    for k in np.arange(lo,hi,.01):
        t=cv2.resize(flat(T),None,fx=f*k,fy=f*k,interpolation=cv2.INTER_AREA).astype(np.float32); m=cv2.resize(T[...,3],None,fx=f*k,fy=f*k,interpolation=cv2.INTER_AREA); m=np.repeat((m>128).astype(np.float32)[...,None],3,2)
        if t.shape[0]>=C.shape[0] or t.shape[1]>=C.shape[1]: continue
        r=cv2.matchTemplate(C,t,cv2.TM_CCOEFF_NORMED,mask=m); r=r[np.isfinite(r)]; best=max(best,(float(r.max()),float(k)))
    return best[1],best[0]
