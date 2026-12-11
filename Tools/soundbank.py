"""Build the in-game PCM bank from locally generated ElevenLabs audio.
Run with the original Call00..14, Spot00..14, Alt00..01 and Track00..07 MP3s in Saved/Eleven.
The 48 kHz stereo soundtrack and mono calls are mixed by RushAudio.cpp."""
from pathlib import Path
import subprocess,struct
import numpy as np
from horns import stadium_mix
root=Path(__file__).resolve().parents[1]
dest=root/'Content/Sound'
dest.mkdir(parents=True,exist_ok=True)
rate=48000
def read(name,channels):
    source=root/'Saved/Eleven'/(name+'.mp3')
    args=['ffmpeg','-v','error','-i',str(source),'-ac',str(channels),'-ar',str(rate),'-f','f32le','-']
    return np.frombuffer(subprocess.check_output(args),dtype='<f4').reshape((-1,channels)).astype('float64')
def normalize(x,rms):
    signal=np.sqrt(np.mean(x**2))
    return np.tanh(x*rms/max(.001,signal))*0.95
def music(i,tempo):
    x=read(f'Track{i:02d}',2)
    # Compare the onset envelopes around potential downbeats. Search for a
    # matching groove near the expected 16 bars, then refine on the waveform.
    hop=240
    frame=x[:len(x)//hop*hop].mean(axis=1).reshape(-1,hop)
    ft=np.abs(np.fft.rfft(frame*np.hanning(hop),n=512))
    bands=np.stack([ft[:,a:b].sum(axis=1) for a,b in [(0,3),(3,10),(10,34),(34,144)]],axis=1)
    env=np.log1p(bands)
    env=(env-env.mean(axis=0))/(env.std(axis=0)+.00001)
    step=60*rate/tempo/hop
    blend=round(step*2)
    best=None
    for beats in [64,60,56,48]:
        target=round(step*beats)
        spread=round(.022*target)
        for start in range(round(.28*rate/hop),round(3.7*step),8):
            end=min(len(env)-blend-90,start+target+spread)
            offsets=np.arange(start+target-spread,end,3)
            if not len(offsets):continue
            region=env[offsets[:,None]+np.arange(blend)]
            error=((region-env[start:start+blend])**2).mean(axis=(1,2))
            cost=error+.15*((offsets-start-target)/spread)**2+.014*(64-beats)
            k=np.argmin(cost)
            proposal=(cost[k],start,offsets[k])
            if best is None or proposal[0]<best[0]:best=proposal
    score,a,b=best
    left=a*hop;right=b*hop;fade=blend*hop
    y=x.mean(axis=1)
    correlation=np.correlate(y[right-750:right+fade+750:3],y[left:left+fade:3],mode='valid')
    right+=int(correlation.argmax())*3-750
    # The last sample leads directly into the selected phrase, avoiding MP3 padding.
    loop=x[left+fade:right+fade].copy()
    theta=np.linspace(0,np.pi/2,fade)[:,None]
    loop[-fade:]=x[right:right+fade]*np.cos(theta)+x[left:left+fade]*np.sin(theta)
    loop=normalize(loop,.155)
    if i==5:loop=stadium_mix(loop,rate)
    seam=np.abs(loop[0]-loop[-1]).max()
    assert len(loop)>rate*18 and seam<.21 and np.isfinite(loop).all()
    print('Loop',i,round(len(loop)/rate,2),'s. Boundary delta',round(seam,4),'RMS',round(np.sqrt((loop**2).mean()),4))
    return loop
def call(i,group="Call"):
    x=read(f'{group}{i:02d}',1)
    active=np.flatnonzero(np.abs(x[:,0])>.007)
    x=x[max(0,active[0]-2400):active[-1]+4800]
    fade=np.linspace(0,1,720)[:,None]
    x[:720]*=fade;x[-720:]*=fade[::-1]
    return normalize(x,.21)
def write(f,x):
    pcm=(x*32767).astype('<i2')
    f.write(struct.pack('<i',pcm.size))
    f.write(pcm.tobytes())
path=dest/'Glasswater.bank'
with path.with_suffix('.tmp').open('wb') as f:
    f.write(b'OTR2')
    for i,bpm in enumerate([120,128,112,132,120,160,124,136]):write(f,music(i,bpm))
    for group,count in [('Call',15),('Spot',15),('Alt',2)]:
        for i in range(count):write(f,call(i,group))
path.with_suffix('.tmp').replace(path)
