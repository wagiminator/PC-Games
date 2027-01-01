"""The shopping presenter gets dark hair. host_hair.py (once, on fresh cut-outs)"""
import numpy as np, colorsys; from PIL import Image
from PIL import ImageFilter
for n,cut in (('host',.455),('host_panic',.45),('host_cry',.48),('host_mess',.455)):
    p=f'data/img/{n}.png'; im=Image.open(p).convert('RGBA'); a=np.asarray(im).astype(np.float32); hsv=np.asarray(im.convert('RGB').convert('HSV')).astype(np.float32); h=hsv[...,0]*360/255; s=hsv[...,1]/255; H=a.shape[0]
    m=((h>31)&(h<62)&(s>.2)).astype(np.float32); m[int(H*cut):]=0; m=np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.GaussianBlur(.8))).astype(np.float32)/255
    l=(a[...,0]*.3+a[...,1]*.59+a[...,2]*.11)/255; dark=np.stack([l**1.25*132+8,l**1.35*78+5,l**1.45*58+6],-1); a[...,:3]=a[...,:3]*(1-m[...,None])+dark*m[...,None]; Image.fromarray(a.clip(0,255).astype(np.uint8),'RGBA').save(p,optimize=True)
