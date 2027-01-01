"""For every board picture: where the repeating middle begins and ends without a visible seam, and how far below the upper edge of the picture one walks. Writes src/boards.h"""
import cv2,numpy as np,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); N=[f'{i}' for i in range(1,7)]+[f'{f}{i}' for f in range(2,8) for i in range(1,7)]; out=[]
for n in N:
    im=cv2.imread(f'{R}/data/img/board{n}.png',cv2.IMREAD_UNCHANGED).astype(np.float32); h,w=im.shape[:2]; a=im[...,3:]/255; p=np.concatenate([im[...,:3]*a,im[...,3:]],2); best=(1e18,0,0)
    for x in range(100,230,2):
        for e in range(x+380,w-125,2):
            d=np.abs(p[:,x-4:x+10]-p[:,e-4:e+10]).mean(); d*=1-.0002*(e-x)
            if d<best[0]: best=(d,x,e)
    cover=(im[...,3]>120).mean(1); top=int(np.argmax(cover>.8)); out.append((n,best[1],best[2],top)); print(n,w,h,'seam %.1f'%best[0],best[1:],'top',top)
open(f'{R}/src/boards.h','w').write('// made by tools/seams.py: number of the board, the repeating middle from .. to, the height of the walking edge (pixels of the picture)\nstruct BoardCut { int id, a, e, top; };\nstatic const BoardCut BOARDS[] = {'+', '.join('{%s, %d, %d, %d}'%o for o in out)+'};\n')
