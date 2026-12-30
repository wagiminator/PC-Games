# the sand before the listener: one closed wave without holes, whose crests cover the ends of the arches
import cv2, numpy as np, scipy.ndimage as nd
def front(body, sand):
    H,W=sand.shape[:2]; a=sand[...,3]/255.; lum=sand[...,0].astype(np.float32); B=body[...,3]/255.; ys=np.arange(H)[:,None]
    solid=nd.binary_opening(a>.75,iterations=3); L,n=nd.label(solid); base=np.isin(L,np.unique(L[235:240][L[235:240]>0])); 
    top=np.where(base.any(0),base.argmax(0),200).astype(np.float32)                      # where the painted sand begins
    crest=nd.grey_erosion(top,size=34); crest=np.minimum(crest,204)                      # every crest a little wider, so that it covers the ends beside it
    foot=np.where((B>.5).any(0),H-1-(B[::-1]>.5).argmax(0),0)                            # the lower edge of the skin: the sand reaches above it
    foot=np.where(foot>195,foot-24,H); foot=nd.grey_erosion(foot,size=31); crest=np.minimum(crest,foot)
    crest=nd.gaussian_filter1d(np.clip(crest,146,204),8); rng=np.random.default_rng(4); crest+=nd.gaussian_filter1d(rng.normal(0,1,W),3)*4+nd.gaussian_filter1d(rng.normal(0,1,W),11)*9
    cover=np.clip((ys-crest[None]+3)/10.,0,1); x=np.arange(W); side=np.clip(np.minimum(x/170.,(W-x)/110.),0,1)**1.3; low=np.clip((262-ys)/34.,0,1); cover=cover*side[None]
    known=nd.binary_erosion(base&(a>.9),iterations=3); wa=np.clip((nd.minimum_filter(np.where(B>.03,0,a),5)-.25)/.6,0,1)
    inp=cv2.inpaint(np.clip(lum,0,255).astype(np.uint8),((~known)*255).astype(np.uint8),9,cv2.INPAINT_TELEA).astype(np.float32); inp=cv2.GaussianBlur(inp,(0,0),6)
    lit=np.exp(-((ys-crest[None])/14.)**2)*16-np.exp(-((ys-crest[None]-30)/16.)**2)*12; grain=cv2.GaussianBlur(rng.normal(0,1,(H,W)).astype(np.float32),(0,0),.8)*9; inp=np.clip(inp*.45+214*.55+lit+grain,130,248)
    fill=lum*wa+inp*(1-wa)
    below=np.arange(H)[:,None]>250; fill=np.where(below,fill[250][None],fill)
    # the painted spray stays, thin leftovers of the outline go
    spray=np.where(base,0,a); thin=nd.binary_opening(spray>.03,iterations=2); spray=spray*nd.binary_dilation(thin,iterations=3); spray=spray*np.clip((ys-104)/14.,0,1)
    A=np.maximum(cover,spray*(1-cover))*low; out=np.dstack([fill]*3+[A*255]); return np.clip(out,0,255).astype(np.uint8), crest
if __name__=='__main__':
    B=__import__('os').path.join(__import__('os').path.dirname(__file__),'..','data','img')
    import sys; src=sys.argv[-1] if sys.argv[-1].endswith('.png') else B+'/swim_sand.png'
    s,crest=front(cv2.imread(B+'/swim.png',-1),cv2.imread(src,-1)); cv2.imwrite(B+'/swim_sand.png',s); print('sand front, crest',int(crest.min()),int(crest.max()))
