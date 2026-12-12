import json, pathlib, struct, zlib
def chunk(key,data):
    return struct.pack(">I",len(data))+key+data+struct.pack(">I",zlib.crc32(key+data))
def pixel(x,y):
    a,b=abs(x),abs(y)
    if 110000<x*x+y*y<139000 or min(a,b)<21 and 235<max(a,b)<429: return b'\x56\xff\xed'
    if a<148 and -36<y<27: return b'\xff\xcf\x52'
    if a<195 and -175<y<-74 or a<250 and -116<y<-45 or a<166 and 75<y<145: return b'\xff\x41\x5d'
    return b'\x10\x0e\x28'
data=b''.join(b'\0'+b''.join(pixel(x,y) for x in range(-512,512)) for y in range(-512,512))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',1024,1024,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b'')
for name,platform in [('Phone','ios'),('Watch','watchos')]:
    p=pathlib.Path(name+'.xcassets/AppIcon.appiconset')
    p.mkdir(parents=True,exist_ok=True)
    info=dict(version=1,author="xcode")
    (p.parent/'Contents.json').write_text(json.dumps(dict(info=info)))
    (p/'icon.png').write_bytes(png)
    item=dict(filename="icon.png",idiom="universal",platform=platform,size="1024x1024")
    (p/'Contents.json').write_text(json.dumps(dict(info=info,images=[item])))
