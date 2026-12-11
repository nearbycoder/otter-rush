"""Pack the Blender export and the finished mix. No voice keys or runtimes required."""
import gzip, io, json, struct, subprocess
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
dest=root/'docs/play'
out=io.BytesIO()
layout=[]
with open(root/'Saved/Reef.bin','rb') as f:
    for _ in range(struct.unpack('<i',f.read(4))[0]):
        name,n,m=struct.unpack('<48sii',f.read(56))
        name=name.rstrip(b'\0').decode()
        vertices=np.frombuffer(f.read(n*40),'<f4').reshape(-1,10)
        indices=np.frombuffer(f.read(m*12),'<u4')
        assert n<65536 and indices.max()<n
        if name in ['Confetti','Drop','Petal','Ripple','Wake','Foam']: continue
        # Store each axis as 16 bits over the local bounds. Color is sRGB.
        pos=vertices[:,:3]
        scale=np.maximum(.00001,np.abs(pos).max(axis=0)/32767)
        layout.append([name,n,m,scale.tolist()])
        out.write((pos/scale).round().astype('<i2').tobytes())
        out.write((vertices[:,3:6]*127).round().astype('i1').tobytes())
        out.write((np.clip(vertices[:,6:9],0,1)**(1/2.2)*255).round().astype('u1').tobytes())
        out.write(vertices[:,9].astype('u1').tobytes())
        if n%2: out.write(b'\0')
        out.write(indices.astype('<u2').tobytes())
header=json.dumps(layout,separators=(',',':')).encode()
if len(header)%2: header+=b' '
(dest/'reef.bin').write_bytes(gzip.compress(struct.pack('<I',len(header))+header+out.getvalue(),mtime=0))

def pack(samples,channels,rate):
    return subprocess.check_output(['ffmpeg','-hide_banner','-loglevel','error','-f','s16le','-ar','48000',
        '-ac',str(channels),'-i','pipe:0','-map_metadata','-1','-b:a',rate,'-f','mp3','pipe:1'],input=samples)

with open(root/'Content/Sound/Glasswater.bank','rb') as f:
    assert f.read(4)==b'OTR2'
    def clip():return f.read(2*struct.unpack('<I',f.read(4))[0])
    for i in range(8):
        audio=clip()
        # Padding for MP3 decoding, then use the exact length of each musical loop.
        compressed=pack(audio[-4800*4:]+audio+audio[:4800*4],2,'144k')
        (dest/f'beat{i}.bin').write_bytes(struct.pack('<I',len(audio)//4)+compressed)
    calls=bytearray()
    offsets=[]
    for i in range(32):
        data=clip()
        if i>=15 and i not in (20,26,27,28,29):offsets.append(None);continue
        calls.extend(bytes(9600))
        offsets.append([len(calls)/96000,len(data)/96000])
        calls.extend(data)
    assert not f.read(1)
    info=json.dumps(offsets,separators=(',',':')).encode()
    (dest/'calls.bin').write_bytes(struct.pack('<I',len(info))+info+pack(calls,1,'80k'))
