import sys; from PIL import Image,ImageDraw
im=Image.new('RGB',(1000,1400),'#101820'); d=ImageDraw.Draw(im); C=['#ccc','#f66','#fa0','#6f6','#88f']; q=0
for l in open(sys.argv[1]):
    w=l.split(); v=[float(x)*2 for x in w[1:]]
    if w[0]=='S': d.line(v[:4],fill=C[int(v[4]/2)],width=4)
    if w[0] in 'CH': d.ellipse([v[0]-v[2],v[1]-v[2],v[0]+v[2],v[1]+v[2]],outline='#ff0',width=3)
    if w[0]=='F': d.line(v,fill='#fff',width=26)
    if w[0]=='T': q+=1; d.line(v[1:],fill=(80+q*6,220-q*5,255),width=1)
im.save(sys.argv[2])
