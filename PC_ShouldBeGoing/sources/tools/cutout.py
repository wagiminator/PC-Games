"""Cuts the sheets and the painted walks into sprites and makes the pictures for the screens. python3 tools/cutout.py
Every sprite is a JPEG with the colours and a grey PNG beside it (_a) that says what is solid; 1.5 of its pixels are one unit of the game (things.cpp)."""
import cv2,numpy as np,scipy.ndimage as nd,sys
from figures import *
O=R+'/data/img/'; DENSE=1.5; K=.5*DENSE; size=0
def keep(n,c,k):
    """shrinks by k and writes; colours run on below the edge so that no dark or light rim appears"""
    global size
    c=c.astype(np.float32); c[...,:3]*=c[...,3:]/255; c=cv2.resize(c,None,fx=k,fy=k,interpolation=cv2.INTER_AREA); a=c[...,3]; rgb=np.where(a[...,None]>0,c[...,:3]*255/np.maximum(a[...,None],1),0)
    i=nd.distance_transform_edt(a<160,return_distances=False,return_indices=True); rgb=np.where((a<160)[...,None],rgb[i[0],i[1]]*.75+np.where(a[...,None]>40,rgb,rgb[i[0],i[1]])*.25,rgb); b=cv2.GaussianBlur(rgb,(0,0),5); rgb=np.where((a<2)[...,None],b,rgb)
    cv2.imwrite(O+n+'.jpg',rgb.clip(0,255).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,90,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444]); cv2.imwrite(O+n+'_a.png',a.clip(0,255).astype(np.uint8),[cv2.IMWRITE_PNG_COMPRESSION,9]); size+=sum(os.path.getsize(O+n+e) for e in ('.jpg','_a.png'))
A='{0}_1 {0}_x {0}_talk {0}_tired {0}_go {0}_sit'; B='{0}_1 {0}_talk {0}_x {0}_tired {0}_go {0}_sit'; two=lambda s,a,b:s.format(a)+' '+s.format(b)
# how much larger (or smaller) a pose is drawn on its sheet than the first one; those not named: coats 0.97, all others 1
SIZE=dict(ka_go=.94,ge_go=.94,ju_go=.99,fi_go=1,sb_go=1,bb_sit=1.06,ku_tired=1.03,he_turn=1.04,he_sit=1.02,he_last=.99,wa_go=.99,mi_go=.98,th_go=1,la_go=.98,co_go=.98,do_talk=1.05,fe_go=1)
# painted walks: the file, and how much larger the figure is there than on the sheet
WALK=dict(ka=('ka',1.31),ge=('ge',1.35),ju=('ju',1.29),fi=('fi',1.40),sb=('sb',1.48),bb=('bb',1.82),ku=('ku',1.21),he=('he2',.77),wa=('wa',.97),ma=('ma',1.26),cl=('cl',1.32),bi=('bi',1.29),sa=('sa',1.28),th=('th',1.26),gi=('gi',1.33),oy=('oy',1.32),kn=('kn',1.32),un=('un',1.32),co=('co',1.31),de=('de',1.27),do=('do',1.37))
DROP='ka_x ge_x ju_x fi_x ku_x sb_2 bb_2 wa_x he_x'.split()
def figures():
    F={}; S=[('g1',(3,3,3,3),two(A,'ka','ge')),('g2',(3,3,3,3),two(A,'ju','fi')),('g3',(6,3,3,3),'sb_1 bb_1 sb_2 bb_2 sb_talk bb_talk sb_go bb_run bb_sit '+A.format('ku')),('g4',(4,4),'he_1 he_x he_talk he_tired he_go he_turn he_sit he_last'),('g5',(3,3),A.format('wa'))]
    S+=[(g,(3,3,3,3),two(B,a,b)) for g,a,b in (('g6','ma','mi'),('g7','cl','bi'),('g8','sa','th'),('g9','gi','oy'),('g10','kn','la'),('g11','co','de'),('g12','do','fe'))]
    for g,rows,names in S:
        for n,c in cut(g,rows,names,solid=170 if g=='g10' else 40).items():
            if n not in DROP: keep(n,c,K*(1.05 if g=='g4' else 1)/SIZE.get(n,.97 if n.endswith('_go') else 1))
    for n,(f,s) in WALK.items():                                  # all pictures of a walk in one box: the body in the middle, the feet at the bottom
        G=frames('walk_'+f); M=[q[...,3]>60 for q in G]; top=min(np.where(a.any(1))[0].min() for a in M)-6; bot=max(np.where(a.any(1))[0].max() for a in M)+6; mid=np.mean([np.where(a[:int(top+(bot-top)*.62)])[1].mean() for a in M]); wide=max(max(mid-np.where(a.any(0))[0].min(),np.where(a.any(0))[0].max()-mid) for a in M)+8
        x0=int(round(mid-wide)); x1=int(round(mid+wide)); P=int(max(0,-x0,x1-G[0].shape[1],-top,bot-G[0].shape[0]))+2
        for i,q in enumerate(G): q=np.pad(q,((P,P),(P,P),(0,0))); q[...,3]=cv2.GaussianBlur(q[...,3],(0,0),.9); keep(f'{n}_w{i}',q[P+top:P+bot,P+x0:P+x1],K*(1.05 if n=='he' else 1)/s)
        print(n,len(G),end=' ')
def things():
    L=('blower_a','slide_a','water_a','kid_a','table_a','vac_a','gift_a','hour_a','rocket','fire_a')
    for g,rows,names in (('i1',(4,4,4),'coffee_a coffee_b slide_a slide_b table_a table_b table_c clock_a clock_b blower_a blower_b water_a'),('i2',(4,4,4),'water_b opa_a opa_b kid_a kid_b cup photo jacket taxi moon lantern cake'),('i3',(4,4,4,4),'vac_a vac_b pack_a pack_b fire_a fire_b rocket chair cock_a cock_b hour_a hour_b gift_a gift_b door_a door_b')):
        for n,c in cut(g,rows,names,L).items(): keep(n,c,K)
def screens():
    global size
    for n,src in (('garden','garden'),('title','title'),('end','end'),('birthday','birthday'),('xmas','xmas'),('newyear','newyear'),('castle','castle'),('parlour','cake'),('bye','bye')):
        im=cv2.imread(R+f'/img/{src}.png')[...,:3]; h,w=im.shape[:2]; w2=min(w,int(h*16/9)); im=im[:int(w2*9/16),(w-w2)//2:(w-w2)//2+w2]; im=cv2.resize(im,(2560,1440),interpolation=cv2.INTER_AREA)
        if n=='garden':                                            # the lawn becomes a full rectangle: grass from the middle over the corners, with a soft, slightly wavy edge
            G=im.astype(np.float32); g=G[660:1060,760:1960]; g=np.concatenate([g,g[::-1]]); g=np.concatenate([g,g[:,::-1]],1); rng=np.random.default_rng(3); src=g[np.arange(1440)%800][:,np.arange(2560)%2400]; blur=lambda q:cv2.GaussianBlur(q,(0,0),60)
            W=np.cumsum(rng.normal(0,1,2560)); W=cv2.GaussianBlur(W[None].astype(np.float32),(0,0),9)[0]; W-=cv2.GaussianBlur(W[None],(0,0),80)[0]; yy,xx=np.mgrid[0:1440,0:2560].astype(np.float32); inside=np.minimum(np.minimum(xx-520-W[:1440,None]*3,2262-xx-W[1000:2440,None]*3),yy-352-W[None]*3); m=np.clip(inside/7,0,1)
            hole=np.zeros((1440,2560),np.float32); cv2.fillPoly(hole,[np.array([[500,330],[880,330],[860,620],[500,960]])],1); cv2.fillPoly(hole,[np.array([[2040,330],[2290,330],[2290,620]])],1); hole[1180:,480:620]=1; hole=np.clip(cv2.GaussianBlur(hole,(0,0),22)*1.6,0,1)*m; low=np.repeat(cv2.GaussianBlur(G[:,960:1400].mean(1,keepdims=True),(1,0),sigmaX=.1,sigmaY=30),2560,1)
            t=(src-blur(src)+low)[...,:]; im=(G*(1-hole[...,None])+t*hole[...,None]).clip(0,255).astype(np.uint8)
        cv2.imwrite(O+n+'.jpg',im,[cv2.IMWRITE_JPEG_QUALITY,86]); size+=os.path.getsize(O+n+'.jpg')
if __name__=='__main__':
    want=sys.argv[1:]; os.makedirs(O,exist_ok=True)
    if not want: [os.remove(O+f) for f in os.listdir(O)]
    for f in (figures,things,screens):
        if not want or f.__name__ in want: f()
    print(len(os.listdir(O)),'files,',size//1024,'KB')
