"""Glasswater • original 120 BPM, 19-bar trailer cue + one second tail.
Requires NumPy. All instruments and effects are synthesized here, without samples."""
from pathlib import Path
import numpy as np
import wave
from math import pi
saved=Path(__file__).resolve().parents[1]/'Saved'
saved.mkdir(exist_ok=True)
rate=48000
n=39*rate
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
def keys(at,m,d,vol,pan,pluck=False):
    t=span(d)
    p=note(m)*t
    z=tone(p+.25*tone(p*2.003)*np.exp(-12*t))
    z+=.32*tone(2*p)*np.exp(-3*t)+.19*tone(3.008*p)*np.exp(-7*t)
    put(at,z*env(t,.004,.119)*np.exp(-(6.4 if pluck else 1.9)*t),vol,pan,music,.8)
def lead(at,m,d,vol=.137):
    t=span(d)
    p=note(m)*t-.32*(1-np.exp(-t*66))+.043*tone(5.5*t)*np.minimum(1,t*4)
    for sign in [-1,1]:
        a=p*(1+sign*.0027)
        x=tone(a)+.38*tone(a*2)+.2*tone(a*3)+.08*tone(a*5)
        x=x*.71+tone(p)*.52
        put(at,np.tanh(x*1.28)*env(t,.012,.077)*(.75+.25*np.exp(-5*t)),vol*.7,.52*sign,music,.64)
def pad(at,chord,duration=2.23,level=.032):
    t=span(duration)
    for i,m in enumerate(chord):
        p=t*note(m)
        for side in [-1,1]:
            q=p*(1+side*.0035)+rng.random()
            v=sum(tone(q*k)/k**1.4 for k in range(1,7))
            put(at,v*env(t,.093,.41),level,.72*side,music,.27)
def boom(at):
    t=span(1.49)
    put(at,tone(41.2*t+2.2*(1-np.exp(-t*7)))*np.exp(-2.3*t)*env(t,.002,.23),.49,0,dry)
    sweep(at,1.4,False,.067)
# E minor, C major 9, G6, D sus4. The inverted top notes keep the hook continuous.
chords=[[55,59,62,66],[52,55,59,62],[50,55,59,64],[54,57,62,64]]
roots=[28,24,31,26]
order=[0,1,3,0,1,2,3,0,2,3,0,1,2,0,3,1,2,3,0]
motif=[
    [(0,76,2), (3,79,1),(4,83,3),(8,81,2),(11,79,1),(12,76,3)],
    [(0,74,2),(3,76,2),(6,79,3),(10,76,2),(12,74,3)],
    [(0,71,2),(2,74,2),(5,79,3),(8,81,2),(11,83,4)],
    [(0,81,3),(4,78,2),(7,74,1),(9,76,3),(13,71,2)]
]
for bar,ci in enumerate(order):
    at=bar*2
    ch=chords[ci]
    pad(at,ch,2.9 if bar==18 else 2.25,.045 if bar==18 else .028)
    if bar in [0,1,2,7,18]:
        for k in range(8 if bar!=18 else 4):
            keys(at+k*.25,ch[[0,1,3,2,1,3,2,1][k]]+12,.68,.095,(-1)**k*.45,True)
    if bar in [0,7,18]:
        bass(at,roots[ci],1.7)
        boom(at)
    if bar==1:
        kick(2,.9);snare(2.5,.7); kick(3,.85);snare(3.5,.86)
    if bar==2:
        for i in range(12):
            snare(at+(i*.25 if i<4 else 1+(i-4)*.125),.29+.05*i)
    if bar in [3,4,5,6,8,9,10,11,12,13,14,15,16,17]:
        for b in range(4):
            tm=at+.5*b
            if bar!=17 or b<3:kick(tm)
            if b%2:snare(tm)
            hat(tm+.25,True)
            hat(tm+.125)
            if b%2==1:hat(tm+.388)
        if bar in [4,9,13]:kick(at+1.81,.68)
        for step,length,up in [(0,3,0),(3,1,12),(5,2,0),(7,1,7),(8,3,0),(11,2,12),(14,2,0)]:
            bass(at+step*.125,roots[ci]+up,length*.125)
        for j in [0,3,6,10,12]:
            for z,m in enumerate(ch):keys(at+j*.125,m,.36,.052,z*.25-.37,True)
        phrase=(bar-3)%4 if bar<8 else ((bar-8+1)%4 if bar<15 else bar-15)
        for s,m,k in motif[phrase]:
            if bar==17 and s>=10:continue
            lead(at+s*.125,m,k*.125+.05)
            if bar>=8: keys(at+s*.125,m-12,k*.125+.09,.071,.38)
    if bar in [3,8,11,15]:sweep(at,1.6,False,.078)
for at,d in [(1,1),(4,2),(13,1.3),(15,1),(18.0,1),(20.5,1.5),(28.5,1.5),(35.1,.9)]:sweep(at,d,True,.089)
for at in [4,4.5,5,5.5,14.4,17.5,20.05,34.5,36]:kick(at,.84)
for i,nt in enumerate([76,79,83,88]):
    lead(36+i*.116,nt,.32 if i<3 else 1.2,.135)
    keys(36+i*.116,nt-12,1.8,.132,i*.42-.64)
for sec,gain in [(.1875,.173),(.375,.25),(.5625,.135),(.75,.103),(1.125,.066)]:
    shift=round(rate*sec)
    music[shift:]+=gain*echo[:-shift,::-1]
for i in range(13):
    delay=round(rate*(.021+i*.008+rng.uniform(0,.003)))
    music[delay:]+=(.066*np.exp(-.128*i))*echo[:-delay,::(-1 if i%2 else 1)]
duck=(1-.68*np.exp(-np.mod(time,.5)*14))
mix=music*duck[:,None]+dry
# Store the separate master and blend in the captured water, hits and goal calls.
def save(name,arr):
    with wave.open(str(saved/name),'wb') as out:
        out.setparams((2,2,rate,n,'NONE',''))
        stereo=np.tanh(arr*1.15)*np.clip((39-time[:,None])/.9,0,1)
        out.writeframes((stereo*30900).astype('<i2').tobytes())
save('Glasswater.wav',mix)
pcm=saved/'Rush.pcm'
if pcm.exists() and pcm.stat().st_size==4*n:
    fx=np.fromfile(pcm,dtype='<i2').reshape(-1,2)/32768
    # Let commentary come forward for the welcome, kickoff, goals and wall ride.
    duck=np.ones_like(time)
    for start,end in [(.13,2.22),(6.45,7.82),(14.3,15.7),(20,21.7),(23.33,25.5),(34.4,35.93),(36,37.5)]:
        duck=np.minimum(duck,1-.53*np.clip(np.minimum((time-start+.14)/.17,(end+.29-time)/.31),0,1))
    save('TrailerMix.wav',mix*.95*duck[:,None]+fx*1.32)
