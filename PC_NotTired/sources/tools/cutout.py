"""Cuts the sheets (strict grids, already transparent) into sprites of one common scale per sheet, the boards into three parts, the rooms into jpg. python3 tools/cutout.py [sheet ...]"""
import os,sys,cv2,numpy as np,scipy.ndimage as nd,subprocess
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=R+'/data/img/'; only=set(sys.argv[1:]); made=[]; BOX=[]
def shrink(c,k):
    c=c.astype(np.float32); c[...,:3]*=c[...,3:]/255; c=cv2.resize(c,None,fx=k,fy=k,interpolation=cv2.INTER_AREA); a=c[...,3:]; c[...,:3]=np.where(a>0,c[...,:3]*255/np.maximum(a,1),0); return c.clip(0,255).astype(np.uint8)
def grid(sheet,cols,rows,names,k,rowcols=None,dil=4):
    if only and sheet not in only: return
    im=cv2.imread(R+f'/img/{sheet}.png',cv2.IMREAD_UNCHANGED); im[...,3][im[...,3]<14]=0; a=im[...,3]>40; L,n=nd.label(nd.binary_dilation(a,iterations=dil)); H,W=a.shape; com=nd.center_of_mass(a,L,range(1,n+1)); area=nd.sum(a,L,range(1,n+1)); own=np.zeros(n+1,int)
    for i,(c,s) in enumerate(zip(com,area),1): own[i]=0 if s<16 else 1+int(c[1]*cols//W)+cols*int(c[0]*rows//H)
    big=[i for i,s in enumerate(area,1) if s>8000]; print(sheet,len(big),'large parts of',len(names.split())); M=own[L]
    for q,nm in enumerate(names.split(),1):
        if nm=='-': continue
        m=(M==q)&a; y,x=np.where(m); p=6; y0,y1,x0,x1=max(0,y.min()-p),y.max()+p,max(0,x.min()-p),x.max()+p; c=im[y0:y1,x0:x1].copy(); c[~nd.binary_dilation(m[y0:y1,x0:x1],iterations=3)]=0
        c=shrink(c,k); cv2.imwrite(O+nm+'.png',c); made.append(O+nm+'.png'); print(' ',nm,c.shape[1],c.shape[0],end=';')
    print()
HERO='{0}_stand {0}_walk1 {0}_walk2 {0}_jump {0}_fall {0}_inhale {0}_yawn {0}_asleep {0}_cheer {0}_hug {0}_dizzy {0}_wave'
grid('nick',4,3,HERO.format('nick'),.46); grid('nuck',4,3,HERO.format('nuck'),.46)
grid('kids1',4,3,'th_walk1 th_walk2 th_yawn th_float th_awake th_bed sc_walk1 sc_walk2 sc_yawn sc_float sc_awake sc_bed',.46)
grid('kids2',4,3,'de_walk1 de_walk2 de_yawn de_float de_awake de_bed tw_walk1 tw_walk2 tw_yawn tw_float tw_awake tw_bed',.46)
grid('bommel',4,2,'bo_stand bo_jump bo_land bo_shout bo_tired bo_yawn bo_float bo_bed',.9,dil=2)
grid('things',6,4,'cloud1 cloud2 milk socks teddy box clock1 clock2 clock3 candle glass key d_whale d_cake d_rocket d_snail d_train d_moon d_penguin d_lolly d_boat d_dino d_berry d_piano',.5,dil=3)

def free(sheet,rows,names,like=None,k=None,dil=3,big=5000):
    """figures wherever they stand: the large parts are sorted into rows, every small part belongs to the nearest large one; like=(pose, picture): that pose gets the height of that picture"""
    if only and sheet not in only: return
    im=cv2.imread(R+f'/img/{sheet}.png',cv2.IMREAD_UNCHANGED); im[...,3][im[...,3]<14]=0; a=im[...,3]>40; L,n=nd.label(nd.binary_dilation(a,iterations=dil)); area=nd.sum(a,L,range(1,n+1)); ob=nd.find_objects(L); N=names.split()
    top=sorted(range(n),key=lambda i:-area[i])[:len(N)]; assert area[top[-1]]>big,(sheet,[int(area[i]) for i in top]); mid={i:((ob[i][0].start+ob[i][0].stop)/2,(ob[i][1].start+ob[i][1].stop)/2) for i in top}
    line=sorted(top,key=lambda i:ob[i][0].stop); order=[]; 
    for c in rows: order+=sorted(line[:c],key=lambda i:mid[i][1]); line=line[c:]
    own=np.zeros(n+1,int); rest=[i for i in range(n) if area[i]>=16 and i not in top]
    for q,i in enumerate(order,1): own[i+1]=q
    for i in rest:
        y,x=(ob[i][0].start+ob[i][0].stop)/2,(ob[i][1].start+ob[i][1].stop)/2; gap=lambda j:np.hypot(max(ob[j][0].start-y,0,y-ob[j][0].stop),max(ob[j][1].start-x,0,x-ob[j][1].stop)); own[i+1]=1+min(range(len(order)),key=lambda q:gap(order[q]))
    if like: h=ob[order[N.index(like[0])]][0]; k=cv2.imread(O+like[1]+'.png',cv2.IMREAD_UNCHANGED).shape[0]*(like[2] if len(like)>2 else 1)/(h.stop-h.start)
    M=own[L]; print(sheet,'k %.2f'%k,end=' ')
    for q,nm in enumerate(N,1):
        if nm=='-': continue
        m=(M==q)&a; y,x=np.where(m); p=6; y0,y1,x0,x1=max(0,y.min()-p),y.max()+p,max(0,x.min()-p),x.max()+p; c=im[y0:y1,x0:x1].copy(); c[~nd.binary_dilation(m[y0:y1,x0:x1],iterations=3)]=0; c=shrink(c,k); cv2.imwrite(O+nm+'.png',c); made.append(O+nm+'.png'); print(nm,c.shape[1],c.shape[0],end='; ')
    print()
KP='{0}_walk1 {0}_walk2 {0}_yawn {0}_float {0}_awake {0}_bed {0}_a {0}_b'
for s,a,b in (('kids3','su','pi'),('kids4','ma','hi'),('kids5','sl','no')): free(s,(4,4,4,4),KP.format(a)+' '+KP.format(b),(b+'_walk1','th_walk1',.98))
BO='{0}_stand {0}_jump {0}_land {0}_shout {0}_tired {0}_yawn {0}_float {0}_bed'
free('wumms',(4,4),BO.format('wu'),('wu_stand','bo_stand',1.05)); free('troete',(4,4),BO.format('tr'),('tr_stand','bo_stand',1.06)); free('sonne',(4,4),BO.format('so'),('so_stand','bo_stand',1.05)); free('puenktchen',(4,4),'pu_stand pu_scare pu_land pu_laugh pu_shout pu_yawn pu_float pu_bed',('pu_stand','bo_stand',1))
free('wurzel',(4,4),'wz_stand wz_hold wz_jump wz_land wz_shout wz_tired wz_yawn wz_bed',('wz_stand','bo_stand',1.06)); free('schnuppe',(4,5),'sc2_stand sc2_wave sc2_jump sc2_land sc2_shout sc2_tired sc2_yawn sc2_float sc2_bed',('sc2_stand','bo_stand',1.08))
free('blubb',(4,4),'bl_stand - bl_laugh bl_up bl_land bl_shout bl_float bl_bed',('bl_stand','bo_stand',1.06))
free('blubb2',(2,2),'bl_tired bl_yawn bl_slide bl_jump',('bl_tired','bo_tired',1.04))
DR='d_knight d_octopus d_teapot d_tub d_cat d_pancake d_hedgehog d_pirate d_cactus d_giraffe d_wheel d_fox d_tree d_fish d_bear d_melon d_globe d_elephant d_cheese d_frog d_zebra d_marsh d_turtle d_kite'
free('dreams2',(6,6,6,6),DR,k=.53); free('dreams3',(6,6,6,6),'d_swans d_ladybird d_volcano d_robot d_tiger d_jelly d_sock d_igloo d_guitar d_cocoa d_squirrel d_sand d_button d_owl d_beetles d_strawb d_sheep d_flower d_bee d_croc d_chest d_hippo d_mouse d_heart',k=.53)
free('gear',(6,6,6,6),'tramp1 tramp2 loco wagon potty duck drum1 drum2 pot fan lantern pillow burst feather lamp star1 star0 soap bed0 pollen brick note shoot bottle',k=.53)
if not only or 'boards' in only:
    im=cv2.imread(R+'/img/boards.png',cv2.IMREAD_UNCHANGED); im[...,3][im[...,3]<14]=0; a=im[...,3]>60; L,n=nd.label(nd.binary_dilation(a,iterations=3)); box=[(s[0].start,s[0].stop,s[1].start,s[1].stop) for i,s in enumerate(nd.find_objects(L),1) if (L[s]==i).sum()>20000]; box.sort(); print('boards',box)
    for i,(y0,y1,x0,x1) in enumerate(box): c=im[y0:y1,x0:x1]; cv2.imwrite(O+f'board{i+1}.png',shrink(c,1200/c.shape[1])); made.append(O+f'board{i+1}.png')
for f in range(2,8):
    if only and f'boards{f}' not in only: continue
    im=cv2.imread(R+f'/img/boards{f}.png',cv2.IMREAD_UNCHANGED); im[...,3][im[...,3]<14]=0; a=im[...,3]>60; L,n=nd.label(nd.binary_dilation(a,iterations=3)); box=[(s[0].start,s[0].stop,s[1].start,s[1].stop) for i,s in enumerate(nd.find_objects(L),1) if (L[s]==i).sum()>20000]; box.sort(); print('boards',f,len(box),[b[1]-b[0] for b in box])
    for i,(y0,y1,x0,x1) in enumerate(box): c=im[y0:y1,x0:x1]; cv2.imwrite(O+f'board{f}{i+1}.png',shrink(c,1200/c.shape[1])); made.append(O+f'board{f}{i+1}.png')
if made: subprocess.run(['pngquant','--force','--ext','.png','--speed','1','--quality','45-98']+made)
for n in ['house','room1','room2','room3','room4','room5']+[f'r{i}{j}' for i in range(2,8) for j in range(1,6)]+['r81','r82','ending']:
    if only and n not in only: continue
    f=R+f'/img/{n}.png'; f=f if os.path.exists(f) else R+f'/img/{n}.webp'
    if not os.path.exists(f): print('no',n); continue
    im=cv2.imread(f)[...,:3]; h,w=im.shape[:2]; w2=min(w,int(h*16/9)); im=im[h-int(w2*9/16):,(w-w2)//2:(w-w2)//2+w2]; im=cv2.resize(im,(2560,1440),interpolation=cv2.INTER_AREA)
    if n not in ('house','ending'): im=cv2.GaussianBlur(im,(0,0),1.6); im=(im.astype(np.float32)*(.82 if n=='r82' else .76)+np.array([34,16,20],np.float32)*.5).clip(0,255).astype(np.uint8)      # further away and darker than the figures
    cv2.imwrite(O+n+'.jpg',im,[cv2.IMWRITE_JPEG_QUALITY,86 if n in ('house','ending') else 76,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_420]); print(n,w,h,end='; ')
