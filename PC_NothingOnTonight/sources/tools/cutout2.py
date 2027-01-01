"""Cuts the sheets of the six later programmes (strict grids, already transparent) into sprites, and the panoramas into jpg. python3 tools/cutout2.py [name ...]"""
import os,sys,cv2,numpy as np,scipy.ndimage as nd,subprocess
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=R+'/data/img/'; only=set(sys.argv[1:]); made=[]
def save(name,im,m,h):
    y,x=np.where(m); p=5; y0,y1,x0,x1=max(0,y.min()-p),y.max()+p,max(0,x.min()-p),x.max()+p; c=im[y0:y1,x0:x1].astype(np.float32).copy(); c[~nd.binary_dilation(m[y0:y1,x0:x1],iterations=3)]=0
    k=min(1,h/max(c.shape[:2])); c[...,:3]*=c[...,3:]/255
    if k<1: c=cv2.resize(c,None,fx=k,fy=k,interpolation=cv2.INTER_AREA)
    a=c[...,3:]; c[...,:3]=np.where(a>0,c[...,:3]*255/np.maximum(a,1),0); cv2.imwrite(O+name+'.png',c.clip(0,255).astype(np.uint8)); made.append(O+name+'.png'); print(name,c.shape[1],c.shape[0],end='; ')
def grid(sheet,cols,rows,names,h):
    if only and sheet not in only: return
    im=cv2.imread(R+f'/img/{sheet}.png',cv2.IMREAD_UNCHANGED); im[...,3][im[...,3]<14]=0; a=im[...,3]>40; L,n=nd.label(nd.binary_dilation(a,iterations=4)); H,W=a.shape; com=nd.center_of_mass(a,L,range(1,n+1)); area=nd.sum(a,L,range(1,n+1)); own=np.zeros(n+1,int)
    for i,(c,s) in enumerate(zip(com,area),1): own[i]=0 if s<16 else 1+int(c[1]*cols//W)+cols*int(c[0]*rows//H)
    big=[i for i,s in enumerate(area,1) if s>20000]; print(sheet,len(big),'large parts')
    M=own[L]
    for k,nm in enumerate(names.split(),1):
        if nm!='-': save(nm,im,(M==k)&a,h)
    print()
grid('opera1',4,3,'ten_sing ten_hit ten_knee ten_dead ten_bow ten_stab sop_sing sop_in sop_fall swan horse hand_eat',560)
grid('opera2',4,3,'con_back con_rage trombone timpani prompt sack lustre old_man old_lady tomato roses dragon',520)
grid('shop1',4,3,'host host_panic host_cry host_mess girl phone phone_off buzzer robot robot_bad heart parcels',580)
grid('shop2',4,3,'p_duck p_blender p_vac p_knives p_banana p_fish p_gnome p_hair p_cactus p_broom p_toast p_bike',460)
grid('art1',4,3,'st_throw st_sneak st_shy st_arm cri cri_joy cri_wet cle cle_carry gua_sleep gua_up putto',560)
grid('art2',4,3,'putto_hit lady noble noble_bad lobster pear grapes vase b_red b_blue b_yellow rider',560)
grid('frames',3,2,'f_pop f_dots f_sketch f_tiles f_neon f_flip',520)
grid('moon1',4,3,'as_jump as_golf as_hit as_flag cow_moon ali ali_hit rover lander satellite earth rocket',560)
grid('moon2',4,3,'mo_sulk mo_shout mo_hit mo_eye star lamp dir camman sweeper fan cheese mooncos',620)
grid('train1',4,3,'dog dog_think dog_shock cou cou_c but but_c col col_c cook cook_c parrot',560)
grid('train2',4,3,'co_lie co_sit co_sneak co_hang wai wai_cat tureen soup soup_c brake case twins',580)
grid('hen',4,3,'hen hen_laugh hen_hit hen_rage hen_fly hen_sleep hen_peek chick egg egg_flat ann ann_sleep',620)
if made: subprocess.run(['pngquant','--force','--ext','.png','--speed','1','--quality','80-98','--skip-if-larger']+made)
def jpg(name,src,y0=0,y1=1):
    if only and src not in only: return
    im=cv2.imread(R+f'/img/{src}.png'); h=im.shape[0]; im=im[int(y0*h):int(y1*h)]; im=cv2.resize(im,(5760,1440),interpolation=cv2.INTER_AREA); cv2.imwrite(O+name+'.jpg',im,[cv2.IMWRITE_JPEG_QUALITY,88]); print(name)
    return im
jpg('opera','bg_opera'); jpg('shop','bg_shop'); jpg('gallery','bg_art'); jpg('sofa','bg_sofa')
if not only or 'bg_moon' in only:                              # the ground on its own: the sky is a piece of cloth that can come down
    im=cv2.imread(R+'/img/bg_moon.png'); h,w=im.shape[:2]; im=im[int(.01*h):int(.985*h),int(.006*w):int(.994*w)]; im=cv2.resize(im,(5760,1440),interpolation=cv2.INTER_AREA); l=cv2.GaussianBlur(im.max(2),(0,0),3); top=np.zeros(5760,int)
    for x in range(5760): r=np.nonzero(l[600:,x]>62)[0]; top[x]=600+(r[0] if len(r) else 160)
    top=nd.median_filter(top,9); y=np.arange(1440)[:,None]; a=np.clip((y-top[None]+2)/3,0,1); cut=560; cv2.imwrite(O+'moon.png',np.dstack([im,a*255]).clip(0,255).astype(np.uint8)[cut:]); print('moon, first row',cut,'horizon',top.min(),top.max())
    subprocess.run(['pngquant','--force','--ext','.png','--speed','1','--quality','75-95','--skip-if-larger',O+'moon.png'])
if not only or 'bg_train' in only:                             # the windows are holes: the night runs past behind them
    im=cv2.imread(R+'/img/bg_train.png'); h=im.shape[0]; im=im[int(.045*h):int(.956*h)]; im=cv2.resize(im,(5760,1440),interpolation=cv2.INTER_AREA).astype(np.float32); m=np.minimum(im[...,2],im[...,0])-im[...,1]; red=im[...,2]-im[...,0]; a=1-np.clip((m-30)/150,0,1); k=np.clip(a,.1,1)[...,None]; im=np.clip((im-(1-k)*np.array([255,0,255],np.float32))/k,0,255); s=np.maximum(0,im[...,0]-im[...,1]); im[...,0]-=s*(a<1); a[a<.05]=0
    cv2.imwrite(O+'train.png',np.dstack([im,a*255]).clip(0,255).astype(np.uint8)); subprocess.run(['pngquant','--force','--ext','.png','--speed','1','--quality','75-95','--skip-if-larger',O+'train.png']); L,n=nd.label(a<.5); print('train, windows',[tuple(v//2 for v in (q[1].start,q[0].start,q[1].stop,q[0].stop)) for q in nd.find_objects(L) if (q[1].stop-q[1].start)>200])
# the three big pictures with holes are kept as jpg plus a grey picture of what is solid (name_a.png), a third of the size
for n,q in (('moon',86),('train',88),('crack',88)):
    if os.path.exists(O+n+'.png'): im=cv2.imread(O+n+'.png',cv2.IMREAD_UNCHANGED); cv2.imwrite(O+n+'.jpg',im[...,:3],[cv2.IMWRITE_JPEG_QUALITY,q]); cv2.imwrite(O+n+'_a.png',im[...,3],[cv2.IMWRITE_PNG_COMPRESSION,9]); os.remove(O+n+'.png')
