"""High Water, 160 BPM. Recut the in-game theme around the gameplay and commentary."""
import struct, json
from pathlib import Path
import numpy as np
import wave
from math import pi
saved=Path(__file__).resolve().parents[1]/'Saved'
saved.mkdir(exist_ok=True)
rate=48000
n=30*rate
rng=np.random.default_rng(224)
dry=np.zeros((n,2))
music=np.zeros_like(dry)
echo=np.zeros_like(dry)
time=np.arange(n)/rate
def note(m): return 440.*2**((m-69)/12)
def tone(phase): return np.sin(phase*(pi*2))
def span(d): return np.arange(round(rate*d))/rate
def env(t,attack,release):
    return np.minimum(t/attack,1)*np.clip((t[-1]-t)/release,0,1)
def put(at,x,vol,pan=0,track=music,send=0):
    i=round(rate*at)
    if i>=n:return
    y=x[:n-i,None]*(vol*np.sqrt([1-pan,1+pan]))
    track[i:i+len(y)] +=y
    if send:echo[i:i+len(y)] += y*send
def noise(t,lo,hi):
    spec=np.fft.rfft(rng.standard_normal(len(t)))
    f=np.fft.rfftfreq(len(t),1/rate)
    v=np.fft.irfft(spec*(1-np.exp(-(f/lo)**3))*np.exp(-(f/hi)**3),n=len(t))
    return v/np.std(v)
def kick(at,power=1):
    t=span(.46)
    p=46*t+2.47*(1-np.exp(-t*53))+1.58*(1-np.exp(-t*20))
    wavelet=np.tanh(1.9*tone(p)+.25*tone(2*p))
    hit=wavelet*np.exp(-8*t)+.18*noise(t,1400,8700)*np.exp(-190*t)
    put(at,hit*env(t,.0008,.09),.64*power,0,dry)
def snare(at,power=1):
    t=span(.258)
    body=tone(188*t+1.16*(1-np.exp(-t*108)))*np.exp(-27*t)
    put(at,body*env(t,.001,.03),.34*power,0,dry)
    for k in range(3):
        t=span(.23)
        clap=noise(t,820,8600)*np.exp(-t*(17 if k==2 else 72))
        put(at+.009*k,clap*env(t,.0006,.05),.117*power,(k-1)*.42,dry,.42)
def hat(at,opened=False):
    t=span(.16 if opened else .067)
    x=noise(t,7250,14900)*np.exp(-t*(23 if opened else 74))
    put(at,x*env(t,.0009,.023),.065 if opened else .046,rng.uniform(-.45,.45),dry)
def sweep(at,duration,rev,amplitude):
    t=span(duration)
    g=(t/t[-1] if rev else 1-t/t[-1])
    for sign in [-1,1]:
        x=noise(t,350,3200)+.46*noise(t,5500,14000)*g
        put(at,x*g**3*env(t,.009,.035),amplitude,.8*sign,dry,.36)
def bass(at,m,d):
    t=span(d)
    p=note(m)*t+.15*(1-np.exp(-t*83))
    x=tone(p)+.33*tone(2*p)+.18*tone(3*p)+.11*tone(4*p)*np.exp(-13*t)
    put(at,np.tanh(x*1.5)*env(t,.006,.036),.315)
def boom(at):
    t=span(1.49)
    put(at,tone(41.2*t+2.2*(1-np.exp(-t*7)))*np.exp(-2.3*t)*env(t,.002,.23),.49,0,dry)
    sweep(at,1.4,False,.067)
# Sample-accurate edit of the original game performance and the stadium score.
with (saved.parent/'Content/Sound/Glasswater.bank').open('rb') as file:
    assert file.read(4)==b'OTR2'
    clips=[]
    for i in range(40):
        size=struct.unpack('<i',file.read(4))[0]
        clips.append(np.frombuffer(file.read(size*2),dtype='<i2')/32768)
track=clips[5].reshape(-1,2)
for bar,src in enumerate([4,5,6,7,8,9,10,11,4,5,6,7,0,1,2,3,8,9,10,11]):
    count=round(rate*1.5)
    at=bar*1.5
    i=bar*count
    fade=round(.016*rate)
    seg=track[(src*count+np.arange(-fade,count))%len(track)].copy()
    if bar:
        alpha=np.linspace(0,1,fade)[:,None]
        music[i-fade:i]=music[i-fade:i]*(1-alpha)+seg[:fade]*alpha
    music[i:i+count]=seg[fade:]
    if bar in [0,1,3,5,8,11,12,16,18]:boom(at)
    if bar not in [4,8,15,19]:
        for step in [0,10] if bar%2 else [0,6,10,14]:
            kick(at+step*.09375,.58 if step==0 else .32)
        for step in [4,12]:snare(at+step*.09375,.58)
        for step in [2,6,10,14]:hat(at+step*.09375)
    if bar in [2,7,10,14,17]:
        for i in range(8):
            snare(at+.75+i*.09375,.1+i*.065)
        sweep(at+.57,.93,True,.08)
    if bar in [0,3,5,11,16,18]:
        sweep(at,1.16,False,.075)
        bass(at,33,1.02)
for t in (.42,1.5,5.57,7.46,9.76,10.88,13.35,15.95,19.6,21.95,24.83,25.8,27):
    kick(t,.74)
    sweep(t-.22,.21,True,.071)
for sec,gain in [(.047,.14),(.14,.11),(.28125,.19),(.5625,.09)]:
    delay=round(sec*rate)
    dry[delay:]+=gain*echo[:-delay,::-1]
depth=np.clip(np.minimum((time-6.27)*8,(7.45-time)*11),0,1)
for ch in range(2):
    soft=np.convolve(music[:,ch],np.ones(52)/52,mode='same')
    music[:,ch]=(1-depth)*music[:,ch]+depth*.61*soft
breaks=np.ones(n)
for at,end in [(1.18,1.5),(4.14,4.5),(10.77,10.93),(12.95,13.47),(16.14,16.5),(23.53,24),(25.43,25.91),(26.7,27)]:
    breaks=np.minimum(breaks,1-.91*np.clip(np.minimum((time-at+.085)/.085,(end-time)/.035),0,1))
mix=music*breaks[:,None]*1.54+dry*.56
# The VO takes are original ElevenLabs recordings. Use breaths and impact pauses
# to make room for the drums rather than dropping the whole bed between cuts.
vo=np.zeros(n)
duck=np.ones(n)
def line(at,index,left=0,right=None,speed=1.045):
    x=clips[index][round(rate*left):round(rate*right) if right else None]
    x=np.interp(np.arange(0,len(x)-1,speed),np.arange(len(x)),x)
    i=round(at*rate)
    x=x[:n-i]
    x=x*env(np.arange(len(x))/rate,.008,.022)
    vo[i:i+len(x)]+=np.tanh(x*1.41)
    duck[i:i+len(x)]=.66
line(.10,38,0,1.25)
line(1.60,38,1.49,3.12)
line(3.10,38,3.42,5.72)
line(5.91,25)
line(7.32,26)
line(9.98,38,9.83,11.65)
line(12.88,38,11.64)
line(16.61,30)
line(21.68,39,3.78,7.82,1.09)
line(25.53,32,0,None,1.17)
line(27.15,39,10.2,11.55)
line(28.34,39,12.02)
# Short stereo slap delays and diffuse arena tails keep the announcer in the room.
speech=np.column_stack([vo,vo])
for j in range(22):
    d=round(rate*(.042+j*.012+rng.uniform(0,.008)))
    speech[d:,j%2]+=vo[:-d]*(.12*np.exp(-.126*j))
ramp=np.cumsum(np.pad(duck,(2400,2400),mode='edge'))
duck=(ramp[4800:]-ramp[:-4800])/4800
pcm=np.fromfile(saved/'Rush.pcm',dtype='<i2').reshape(-1,2)/32768
cuts=json.loads((saved.parent/'Tools/cuts.json').read_text())
pieces=[]
for source,count,kind in cuts:
    fx=pcm[source*800:(source+count)*800].copy()
    fx*=env(np.arange(len(fx))/rate,.016,.03)[:,None]
    pieces.append(fx)
game=np.vstack(pieces)
assert game.shape==(n,2)
master=mix*duck[:,None]+speech*.91+game*.67
master=np.tanh(master*1.19)*np.clip((30-time[:,None])/.53,0,1)
with wave.open(str(saved/'TrailerMix.wav'),'wb') as out:
    out.setparams((2,2,rate,n,'NONE',''))
    out.writeframes((master*31600).astype('<i2').tobytes())
