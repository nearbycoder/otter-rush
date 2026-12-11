"""A syncopated brass section for High Water, in A minor, 160 beats per minute."""
import numpy as np

def stadium_mix(loop, rate):
    rng = np.random.default_rng(843)
    stem = np.zeros_like(loop)
    beat = 60/160
    # Sixteenth-note grid. Phrases alternate with space for the breakbeat.
    phrases = [
        [(0,69,3),(5,72,1.5),(7,76,2),(10,74,1),(12,72,2)],
        [(1,69,2),(4,65,1.5),(7,69,2),(10,72,4)],
        [(0,77,1.5),(3,76,1),(6,72,3),(11,69,1.5),(14,72,1.5)],
        [(0,67,2),(3,72,2),(6,76,1),(9,79,5)],
    ]
    def part(at, midi, duration, detune, pan, weight):
        t = np.arange(round((duration+.078)*rate))/rate
        hz = 440 * 2**((midi-69+detune)/12)
        # Bend up to the note, then increase vibrato as the breath builds.
        bend = -.066*np.exp(-t*73)+.006*np.sin(t*36)*np.minimum(1,t*6)
        phase = 2*np.pi*hz*np.cumsum(1+bend)/rate
        attack = 1-np.exp(-t*134)
        envelope = attack*np.exp(-np.maximum(0,t-duration)*73)*np.minimum(1,(t[-1]-t)*140)
        brightness = .65 + .35*np.exp(-t*13)
        signal = np.zeros_like(t)
        for k in range(1,17):
            formant = .62 + 1.05*np.exp(-((k*hz-1040)/610)**2) + .77*np.exp(-((k*hz-2430)/520)**2)
            signal += formant*np.sin(phase*k+.23*k)*brightness**(k*.43)*attack**(k*.25)/k**.84
        signal = np.tanh(signal*1.36)*envelope
        start = round(at*rate)
        stem[(start+np.arange(len(t)))%len(stem)] += signal[:,None]*weight*np.sqrt([1-pan,1+pan])
    for bar in [0,1,2,3,6,7,8,9,10,11,14]:
        for step,note,ticks in phrases[bar%4]:
            at = bar*4*beat + step*.25*beat + .045 + (.009 if step%2 else 0)
            length = ticks*beat/4
            for transpose,drift,pan,gain in [(0,-.046,-.55,.075),(0,.034,.60,.077),(-12,.012,-.12,.087)]:
                part(at+rng.uniform(0,.012),note+transpose,length,drift,pan,gain)
    send = stem.copy()
    for delay,amount in [(.016,.13),(.036,.08),(.074,.07),(.28125,.17),(.5625,.09)]:
        stem += np.roll(send[:,::-1],round(rate*delay),axis=0)*amount
    return np.tanh(1.04*loop + .85*stem)
