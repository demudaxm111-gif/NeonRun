import json, pathlib, struct, zlib
def chunk(key,data):
    return struct.pack(">I",len(data))+key+data+struct.pack(">I",zlib.crc32(key+data))
def pixel(x,y):
    a=abs(x)
    c=0x301922
    if x*x+y*y<425**2: c=0xff9947
    if a<230 and -90<y<215: c=0x301922
    if a<185 and -60<y<65: c=0xffc478
    if 55<a<111 and -60<y<16: c=0x301922
    if a<205 and 48<y<294-a//2: c=0xd63722
    if a<210 and -318<y<-102 or a<339 and -146<y<-56: c=0xffedb5
    if a<210 and -197<y<-146: c=0x783626
    return c.to_bytes(3,'big')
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
