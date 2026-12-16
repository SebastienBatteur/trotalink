# Recompresse un PNG RGBA 8 bits (sortie de canvas) : filtre adaptatif + zlib 9.
import struct, zlib, sys
def rd(p):
    d=open(p,"rb").read(); i=8; idat=b""
    while i<len(d):
        n,t=struct.unpack(">I4s",d[i:i+8]); c=d[i+8:i+8+n]
        if t==b"IHDR": W,H,bd,ct=struct.unpack(">IIBB",c[:10])
        if t==b"IDAT": idat+=c
        i+=12+n
    assert bd==8 and ct==6
    raw=zlib.decompress(idat); bpp=4; st=W*4; rows=[]; prev=bytearray(st); k=0
    for y in range(H):
        f=raw[k]; line=bytearray(raw[k+1:k+1+st]); k+=1+st
        for x in range(st):
            a=line[x-bpp] if x>=bpp else 0; b=prev[x]; c=prev[x-bpp] if x>=bpp else 0
            if f==1: line[x]=(line[x]+a)&255
            elif f==2: line[x]=(line[x]+b)&255
            elif f==3: line[x]=(line[x]+((a+b)>>1))&255
            elif f==4:
                p=a+b-c; pa,pb,pc=abs(p-a),abs(p-b),abs(p-c)
                line[x]=(line[x]+(a if pa<=pb and pa<=pc else b if pb<=pc else c))&255
        rows.append(line); prev=line
    return W,H,rows
def wr(p,W,H,rows):
    out=bytearray(); prev=bytearray(W*4)
    for line in rows:
        best=None
        for f in range(5):
            r=bytearray([f])
            for x in range(len(line)):
                a=line[x-4] if x>=4 else 0; b=prev[x]; c=prev[x-4] if x>=4 else 0
                if f==0: v=line[x]
                elif f==1: v=line[x]-a
                elif f==2: v=line[x]-b
                elif f==3: v=line[x]-((a+b)>>1)
                else:
                    q=a+b-c; pa,pb,pc=abs(q-a),abs(q-b),abs(q-c)
                    v=line[x]-(a if pa<=pb and pa<=pc else b if pb<=pc else c)
                r.append(v&255)
            s=sum(v if v<128 else 256-v for v in r[1:])
            if best is None or s<best[0]: best=(s,r)
        out+=best[1]; prev=line
    ch=lambda t,d: struct.pack(">I",len(d))+t+d+struct.pack(">I",zlib.crc32(t+d)&0xffffffff)
    open(p,"wb").write(b"\x89PNG\r\n\x1a\n"+ch(b"IHDR",struct.pack(">IIBBBBB",W,H,8,6,0,0,0))+ch(b"IDAT",zlib.compress(bytes(out),9))+ch(b"IEND",b""))
for p in sys.argv[1:]: wr(p,*rd(p))
