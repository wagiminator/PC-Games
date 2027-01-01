# the pantomime horse falls into its two halves
import cv2,numpy as np
im=cv2.imread('data/img/horse.png',cv2.IMREAD_UNCHANGED); 
if im.shape[2]==3: raise SystemExit('no alpha')
h,w=im.shape[:2]; cut=int(w*.50); f=im.copy(); b=im.copy()
for y in range(h): z=cut+int(7*((y//14)%2*2-1)); f[y,:z]=0; b[y,z:]=0
cv2.imwrite('data/img/horse_f.png',f[:,cut-9:]); cv2.imwrite('data/img/horse_b.png',b[:,:cut+9]); print(w,h,cut)
