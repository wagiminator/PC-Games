# rewrites an APK: stored entries aligned to 4 bytes (with the padding field zipalign uses), resources.arsc and media stored
import sys,zipfile,struct
src,dst=sys.argv[1:3]
STORE=('.arsc','.jpg','.png','.ogg','.ttf')
with zipfile.ZipFile(src) as a, zipfile.ZipFile(dst,'w') as z:
    names=sorted(a.namelist(),key=lambda n:(n!='AndroidManifest.xml',n!='classes.dex',n))
    for n in names:
        zi=zipfile.ZipInfo(n,(2026,12,25,0,0,0)); zi.external_attr=0o644<<16
        st=n.endswith(STORE); zi.compress_type=zipfile.ZIP_STORED if st else zipfile.ZIP_DEFLATED
        if st:
            off=z.fp.tell()+30+len(n.encode())
            pad=(-(off+6))%4
            zi.extra=struct.pack('<HHH',0xD935,2+pad,4)+b'\0'*pad
        z.writestr(zi,a.read(n),compresslevel=9)
