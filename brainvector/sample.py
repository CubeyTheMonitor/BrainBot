import struct, pathlib, math
out=bytearray(struct.pack('<4sHHHHI',b'BBV1',160,96,15,0,90))
for i in range(90):
    x=round(65+55*math.sin(i/15))
    y=round(35+20*math.cos(i/15))
    r=[(x,y,30,25),(78,5,4,6+i%15)]
    out.extend(struct.pack('<BBH',0,0,len(r)))
    for a in r: out.extend(bytes(a))
pathlib.Path('BBV.BIN').write_bytes(out)
