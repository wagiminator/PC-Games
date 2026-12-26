# adds what aapt's API 23 table does not know: configChanges "density" (0x1000) and "colorMode" (0x4000); changing them must not restart the game
import struct,sys
p=sys.argv[1]; b=open(p,'rb').read(); old=struct.pack('<I',0x40002fff); assert b.count(old)==1,b.count(old)
open(p,'wb').write(b.replace(old,struct.pack('<I',0x40007fff)))
