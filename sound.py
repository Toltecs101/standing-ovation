"""STANDING OVATION • original procedural sound design and score.

Run with Python, NumPy and SciPy. No samples, downloads or audio devices.
All cue positions are in picture seconds. Set the seed for alternate takes.
"""
from pathlib import Path
import numpy as np
from scipy import signal, ndimage
from scipy.io import wavfile

RATE, DURATION, SEED = 48000, 42.0, 19350826
N = round(DURATION*RATE)
rng = np.random.default_rng(SEED)
rand = rng.uniform
pi = np.pi

def clock(d):
    return np.arange(round(RATE*d)) / RATE

def env(t, *pairs):
    """Piecewise linear envelope of time/value pairs."""
    tt, yy = np.array(pairs).reshape(-1, 2).T
    return np.interp(t, tt, yy)

def noise(t):
    return rng.standard_normal(len(t))

def sweep(t, hz=7):
    n = max(3, round(len(t)*hz/RATE))
    return np.interp(t, np.linspace(0, t[-1], n), rng.standard_normal(n))

def tone(f, phase=0):
    return np.sin(phase + (2*pi/RATE)*np.cumsum(f))

def filter_band(x, lo=0, hi=0, order=2):
    if hi and lo:
        param, mode = [lo, hi], 'bandpass'
    elif lo:
        param, mode = lo, 'highpass'
    else:
        param, mode = hi, 'lowpass'
    return signal.sosfilt(signal.butter(order, param, mode, fs=RATE, output='sos'), x)

def level(x):
    return x / (np.sqrt(np.mean(x*x))+1e-10)

def peak(x):
    return x / (np.max(np.abs(x))+1e-10)

def band(x, lo=0, hi=0, order=2):
    return level(filter_band(x,lo,hi,order))

def shaped(t, a, b):
    return np.minimum(1, t/a) * np.minimum(1, np.maximum(0,t[-1]-t)/b)

def edge(x, attack=.0006, release=.005):
    x = x.copy()
    for v, n in [(x,attack), (x[::-1],release)]:
        m = min(len(x),int(RATE*n))
        v[:m] *= np.linspace(0,1,m)
    return x

def move_into(buf, x, start, gain=1):
    end = min(len(buf), start+len(x))
    lo = max(0, start)
    if end > lo:
        buf[lo:end] += gain*x[lo-start:end-start]

# The first two channels are the listener's ears, the third is the send
# into the building. Stereo time difference and far-ear shadow are optional.
mix = np.zeros((3, N))
def play(at,x,vol,pan=0,room=.4,near=False):
    k = int(round(at*RATE))
    move_into(mix[2], x, k, vol*room)
    for ear in (-1,1):
        away = max(0,-ear*pan)
        delay = round(RATE*.00062*away) if near else 0
        y = x
        if near and away>.08:
            y = (1-.69*away)*x + .69*away*filter_band(x,hi=2700)
        move_into(mix[(ear+1)//2], y, k+delay, vol*np.sqrt(1+ear*pan))

def hall(ch):
    """Asymmetric early bounces and a diffuse, frequency-dependent tail."""
    t = clock(4.15)
    impulse = np.zeros_like(t)
    for delay, amp in [(.024,.32), (.037,-.26), (.051,.21), (.068,.22),
                       (.084,-.13), (.103,.14), (.122,.08), (.171,-.08)]:
        ix = round((delay+rand(-.004,.004))*RATE)
        impulse[ix] = amp * rand(.66,1.12)
    impulse = filter_band(impulse, 60, 6700)
    init = np.clip((t-.041)/.078,0,1)
    for lo,hi,rt,g in [(79,320,3.48,.106),(290,2300,2.9,.29),(2100,9600,1.85,.42)]:
        diffuse = band(noise(t),lo,hi)*init*np.exp(-6.91*t/rt)
        impulse += diffuse * (g/np.linalg.norm(diffuse))
    return signal.oaconvolve(mix[2],impulse)[:N]

def cloth(at,d,vol,pan=0,room=.25):
    t = clock(d)
    src = noise(t)
    grain = np.clip(.6+.21*sweep(t,24)+.11*sweep(t,130),0,2)
    friction = .45*band(src,120,480)+.42*band(src,460,1600)+.33*band(src,2600,5300)
    x = friction*grain*np.sin(t*pi/d)**1.25
    play(at,peak(x),vol,pan,room,True)

def tap(t,f0,length,amount=.04):
    return np.sin(2*pi*f0*(t-.002*amount*np.exp(-t/.002)))*np.exp(-t/length)

def dryclap(scale=1):
    """Rushing air between palms, cupped resonance and three finger slaps."""
    t = clock(.143)
    x = np.zeros_like(t)
    w = noise(t)
    x += .29*band(w,520*scale,1560*scale)*np.exp(-t/.0157)
    x += .44*band(w,1780*scale,9300)*np.exp(-t/.0105)
    x += 1.03*tap(t,rand(810,1270)*scale,.009,-.32)
    x += .35*tap(t,rand(515,700)*scale,.009,.38)
    for delay in [0,rand(.002,.005),rand(.005,.009),rand(.009,.014)]:
        v = clock(.024)
        tick = filter_band(noise(v),800*scale,rand(4200,10900))
        tick *= np.exp(-v/rand(.0016,.0048))
        move_into(x,tick,round(delay*RATE),rand(1.3,2.75))
    return peak(edge(np.tanh(.63*x),.0001))

def clap(at,vol=.36,pan=0,room=1):
    play(at,dryclap(rand(.79,1.07)),vol,pan,room,True)

def applause(start,end,vol,count=48):
    """Independent audience members, each with their own tempo and color."""
    t = clock(end-start)
    crowd = np.zeros((3,len(t)))
    samples = []
    for j in range(29):
        clap1 = dryclap(rand(.79,1.55))
        samples.append(peak(filter_band(clap1,480,rand(4700,11400))))
    for p in range(count):
        pan = rand(-.99,.99)
        period = rand(.194,.404)
        gain = rand(.25,.96)
        at = rand(0,.55)
        while at<t[-1]:
            x = samples[rng.integers(len(samples))]
            k = round(at*RATE)
            amp = gain*rand(.54,1.15)
            move_into(crowd[0],x,k,amp*np.sqrt(1-pan))
            move_into(crowd[1],x,k,amp*np.sqrt(1+pan))
            move_into(crowd[2],x,k,amp)
            at += period * rand(.9,1.12)
            if rand()<.04: at+=.41
    rise = np.clip(t/(.52*(end-start)),0,1)**1.35
    curtain = (.17+.83*rise)*(1+.07*sweep(t,4))*shaped(t,.1,.027)
    for chan in range(3):
        move_into(mix[chan],crowd[chan]*curtain,round(start*RATE),vol)

def step(at,vol,pan,pace=1):
    """A leather heel on loose floorboards, then ball of foot and grit."""
    cloth(at-.17/pace,.23/pace,.115*vol,pan,.35)
    for offset,amp in [(0,1),(rand(.061,.108)/pace,.52)]:
        t = clock(.38)
        v = rand(.87,1.18)
        n = noise(t)
        x = .42*band(n,120,710)*np.exp(-t/.039)
        x += .2*band(n,1200,7200)*np.exp(-t/.016)
        x += .7*tap(t,143*v,.042,.49)+.6*tap(t,73*v,.072,.82)
        x += .45*tap(t,337*v,.027)
        play(at+offset,peak(edge(x,.0018)),amp*vol,pan,.59,True)
    for _ in range(6):
        t = clock(.034)
        x = noise(t)*np.exp(-t/.004)
        play(at+rand(.02,.18)/pace,peak(edge(filter_band(x,980,5500))),rand(.035,.115)*vol,pan,.34)

def breath(at,d,vol,pan,inward=True,room=.10,strained=0):
    """Moving vocal tract noise with a hint of fluttering vocal folds."""
    t = clock(d)
    r = t/d
    u = r if inward else (1-r)
    x = noise(t)
    speed = rand(.86,1.08)*(1.11 if inward else .88)
    air = .21*band(x,162,560)+.11*band(x,2740,6550)
    for pos,f1,f2 in [(0,595,970),(.5,735,1390),(1,871,1780)]:
        weight = np.clip(1-abs(u-pos)*2,0,1)**.72
        air += (.56*band(x,speed*f1*.89,speed*f1*1.14)
                +.58*band(x,speed*f2*.84,speed*f2*1.13))*weight
    air += band(x,2430,3200)*(.21+.17*u)
    hiss = np.clip(.88+.12*sweep(t,14)+.047*sweep(t,83),.25,1.34)
    if strained:
        folds = tone((85+30*u+4*sweep(t,16)+6*sweep(t,70))*speed)
        air += strained*((folds**7+.45*folds)*1.78+.49*air*folds)
        air += strained*(.52*band(folds**7,330,850)+.35*band(x,221,450))
    contour = env(u,0,0,.05,.19,.26,.53,.68,.96,.88,.68,1,0)
    if not inward:
        contour = env(r,0,0,.085,.81,.24,.96,.55,.49,1,0)
    play(at,peak(air*hiss*contour),vol,pan,room,True)

def bow(at,d,notes,vol,pan=0,bright=.28,attack=.24,release=.27,room=.82):
    """A little ensemble of resonant bowed strings under pressure.

    Notes are successive values in Hz, each spaced equally in time. Pitch
    drift is common to all harmonics, but individual modes have their own
    amplitude modulation and slightly stretched tuning.
    """
    t = clock(d)
    f = np.interp(t,np.linspace(0,d,len(notes)),notes)
    f *= 1+.005*sweep(t,5)+.001*sweep(t,50)+.004*np.sin(t*2*pi*rand(4.3,5.8))
    phase = (2*pi/RATE)*np.cumsum(f)
    signal_ = np.zeros_like(t)
    for n in range(1,14):
        amp = (1+.136*sweep(t,7))*rand(.66,1.1)
        gain = 1/(n**(1.59-bright))
        signal_ += amp*gain*np.sin(phase*n*(1+n*n*.000008)+rand(-pi,pi))
    h = band(noise(t),260,3800)
    signal_ += .065*bright*h*(1+.74*np.sin(phase))
    signal_ *= shaped(t,attack,release)**1.4 * np.clip(.81+.16*sweep(t,2),.35,1.3)
    play(at,peak(signal_),vol,pan,room)

def chime(at,freq,vol,pan=0,room=.92,bent=0,backwards=False):
    """A small metal tuning bar struck through frayed felt."""
    t = clock(3.86)
    w = np.zeros_like(t)
    for ratio,gain,decay in [(1.,1.,.91),(1.0047,.37,.78),(2.014,.072,.51),
                             (2.76,.32,.39),(5.405,.19,.24),(8.83,.072,.12),
                             (11.16,.029,.095)]:
        if ratio*freq>18000: continue
        f = ratio*freq * (1+.0017*sweep(t,5)+.0041*np.sin(2*pi*t*4.75)-bent*t/(1+t))
        w += gain*tone(f,rand(0,pi))*np.exp(-t/decay)
    w += .21*band(noise(t),1230,5200)*np.exp(-t/.009)+.27*tap(t,259,.025)
    w = peak(edge(w,.00125,.25))
    if backwards:
        at -= t[-1]
        w = w[::-1]
    play(at,w,vol,pan,room)

def shudder(at,d,vol,pan=0,room=.76,metal=False):
    """Stick-slip wood or fly rail creak with accelerating catches."""
    t = clock(d)
    motor = tone(22+46*np.sin(t*pi/d)**2+sweep(t,26)*11)
    rubbing = np.clip(motor,.0,1)**5
    w = noise(t)
    x = (band(w,115,440)+.52*band(w,440,1600)+.18*band(w,2200,5600))*rubbing
    if metal:
        f = 570+100*t/d+25*sweep(t,7)
        x += (.45+rubbing)*tone(f)
        x += .45*rubbing*tone(2.39*f)
    else:
        x += 1.2*rubbing*tone(226-143*t/d+5*sweep(t,7))
    x = filter_band(x,51,4400)
    play(at,peak(x*shaped(t,.09,.12)),vol,pan,room)

def slam(at,vol,pan=0,room=.85,heavy=1):
    """Metal catch, body and trailing low-frequency air impact."""
    t = clock(2.25)
    w = noise(t)
    x = .82*tone(38+82*np.exp(-t/.059))*np.exp(-t/.43)
    x += .43*band(w,33,105)*np.exp(-t/.31)
    x += .32*band(w,104,628)*np.exp(-t/.14)
    x *= heavy
    x += .24*band(w,409,7100)*np.exp(-t/.042)
    for f in (183,244,459,752,1091):
        x += .12*tap(t,f*rand(.9,1.1),rand(.053,.17))
    play(at,peak(edge(x,.002,.24)),vol,pan,room)

def whoosh(at,d,vol,pan=0,room=.67):
    t = clock(d)
    u = t/d
    v = noise(t)
    x = band(v,55,230)+.35*band(v,380,1100)+.12*band(v,1400,6500)
    x += .65*tone(104-61*u)
    play(at,peak(x*env(u,0,0,.43,.24,.64,1.,.78,.41,1,0)),vol,pan,room)

def snap(at,vol,pan,room=.62):
    """Hard splintering cracks separated by scant milliseconds."""
    for off,g in [(0,1),(.018,.68),(.025,.42),(.084,.57)]:
        t = clock(.23)
        r = rand(.8,1.34)
        w = noise(t)
        x = .42*band(w,860,6600)*np.exp(-t/.017)
        x += 1.1*tap(t,169*r,.028,.35)+.86*tap(t,443*r,.009)
        play(at+off,peak(edge(x,.00038)),vol*g,pan,room,True)

def throat(at,d,vol,pan,freq,rasp=.4,room=.62):
    """Distressed voice. Pulse source, subharmonics, moving formants,
    rough aperiodic noise and parallel distortion."""
    t = clock(d)
    u = t/d
    f = np.interp(t,np.linspace(0,d,len(freq)),freq)
    f *= 1+.024*sweep(t,22)+.009*sweep(t,153)+.016*np.sin(2*pi*6.19*t)
    q = np.cumsum(f)*(1/RATE)
    # Rosenberg-like glottal flow with noisy closure
    a = np.mod(q,1)
    pulse = np.where(a<.44,.5-.5*np.cos(pi*a/.44),
                     np.where(a<.61,np.cos(.5*pi*(a-.44)/.17),0))
    sub = np.sin(q*pi+rand(0,2*pi))
    flutter = .68+.31*sub+.16*np.cos(q*.67*pi)+.07*sweep(t,113)
    larynx = np.diff(pulse*flutter,prepend=0)
    dry = level(larynx)+rasp*band(noise(t),380,5400)*(.61+.39*sub)
    x = .36*level(pulse*flutter-np.mean(pulse*flutter))
    for pos,formants in [(0,(460,960,2270,3300)),(.37,(812,1250,2570,3360)),
                         (.63,(941,1580,2720,3850)),(1,(660,1050,2330,3450))]:
        mask = np.clip(1-abs(u-pos)*2.82,0,1)**.76
        for center,bw,gain in zip(formants,(90,129,198,260),(1,.72,.39,.21)):
            # Gentle resonant skirts prevent whistling at a fixed pitch.
            resonance = band(dry,center-bw,center+bw,1)
            x += mask*gain*resonance
    x = np.tanh(.69*x)
    x *= (.85+.23*sweep(t,16))*(.75+.25*np.cos(2*pi*t*34.7))
    x *= env(u,0,0,.037,.75,.21,1,.45,.78,.67,1,.82,.55,.94,.38,1,0)
    play(at,peak(edge(x)),vol,pan,room,True)

CALL = [659.255,622.254,415.305]  # E, E-flat, A-flat

def atmosphere():
    for pan in (-.84,.84):
        t = clock(DURATION)
        w = noise(t)
        wind = (.53*band(w,32,99)+.3*band(w,98,223)+.17*band(w,279,1350)) * (.83+.2*sweep(t,.73))
        wind += .24*tone(119.78+.071*sweep(t,1.26))
        contour = env(t,0,.86,4,.68,6.7,1,10,.66,12.48,.7,12.52,.34,17,.54,
                      22,.32,22.5,.1,23.36,.47,27.2,.15,28.7,.2,29,1,33,.9,33.3,.23,38.65,.04,42,0)
        play(0,wind*contour,.036,pan,.18)
    # Water and flakes of plaster falling from the vault.
    for at in (.15,1.42,3.06,6.87,8.71,8.97,10.86,14.16,18.54,19.44,27.81,34.76):
        t = clock(.19)
        x = tone(rand(710,1740)+670*(1-np.exp(-t/.045)))*np.exp(-t/.021)
        x += .84*noise(t)*np.exp(-t/.003)
        play(at,peak(edge(x)),rand(.028,.058),rand(-.91,.91),1.45)

def entrance():
    bow(0,6.68,[82.41,82.41,82.4,79.1],.094,.26,.33,.13,2)
    bow(0,5.18,[41.2,41.2,40.97],.117,-.13,.59,.22,1.5)
    bow(1.23,5.6,[166,165,166,174],.056,-.6,.41,1.89,.7)
    bow(3.12,3.55,[246,246,231],.044,.7,.66,1.82,.74)
    for i,at in enumerate((.4,1.22,2,2.77,3.55,4.25)):
        step(at,rand(.21,.27),(-1)**i*.19)
        if i in (1,4):
            cloth(at+.08,.47,.115,(-1)**i*.32,.43)
    breath(.84,1.26,.117,.11)
    breath(2.22,1.69,.094,-.1,False,.13,.14)
    for i,at in enumerate((.18,1.52,3.12)):
        chime(at,CALL[i],.085,-.29,1.36,.012)
    snap(4.45,.207,.31)
    shudder(4.56,1.71,.25,-.64,metal=True)
    shudder(4.52,1.89,.293,.44)
    cloth(4.5,1.71,.169,-.58,.62)
    whoosh(5.45,1.43,.3)
    slam(6.26,.46,-.37,.94)
    for i in range(8):
        step(6.65+i*.75,rand(.209,.244),(-1)**i*.14)
    bow(5.9,6.74,[51.91,51.91,52],.158,0,.25,.58,.65)
    bow(6.08,5.9,[104,103.83,103.4],.067,-.51,.55,.78,1.5)
    bow(6.36,6.1,[311.12,311.12,311,312],.056,.56,.31,1.44,1.2)
    bow(6.45,5.88,[415.3,414.83,413.5],.039,-.33,.44,1.19,1.68)
    breath(7,.85,.112,-.15,True,.10,.15)
    breath(8,1.31,.109,.1,False,.13,.14)
    clap(9.65,.52,.6,1.58)
    breath(9.84,.51,.147,.12,True,.13,.23)
    cloth(9.88,.44,.16,-.45)
    breath(10.68,1.52,.133,-.14,False,.12,.17)
    chime(12.52,207.65,.077,-.3,1.05,.14,True)

def clockwork():
    whoosh(12.26,.44,.155,.31)
    for i,at in enumerate((13.4,14.64,15.82)):
        shudder(at-.644,.52,.134,-.42,.32)
        for j in range(5):
            snap(at-.568+.104*j,rand(.042,.095),.19,.18)
        snap(at-.041,.286,.13,.43)
        # The same bell, three progressively deeper, less plausible strikes.
        chime(at,CALL[i],.302,.13,.83,.004+i*.011)
        chime(at+.002,CALL[i]*.5,.17,.08,.84,.009+i*.022)
        chime(at+.004,CALL[i]*1.194,.059,-.1,1.11,.025)
        t = clock(.21)
        x = tap(t,289,.044,.53)+.54*band(noise(t),560,4700)*np.exp(-t/.022)
        play(at,peak(edge(x)),.21,.06,.61)
    bow(13.48,3.91,[76,79,87,86],.108,-.29,.61,1.6,.52)
    bow(14.14,3.33,[148,149,154,159],.077,.33,.54,1.53,.52)
    shudder(16.41,.38,.267,.53,.8,True)
    snap(16.79,.314,-.31,.84)
    whoosh(16.73,1.13,.46,0)
    cloth(16.89,.74,.32,-.13,.91)
    shudder(16.84,.73,.268,.28,.93)
    slam(17.54,.76,-.04,.77)
    snap(17.56,.32,.02,1.2)
    for i in range(8):
        snap(17.61+i*.047,.105*np.exp(-.16*i),rand(-.52,.52),.69)

def bow_and_turn():
    bow(17.51,5.02,[32.7,32.7,32.73,30.87],.191,0,.53,.13,.21)
    bow(17.72,4.82,[130.8,130.82,137,146.8],.073,.36,.61,.64,.15)
    bow(18.11,4.47,[196.1,196,189,184],.057,-.55,.68,1.06,.21)
    shudder(18.17,.72,.098,-.19,1.07,True)
    breath(18.02,.72,.169,.13,True,.11,.31)
    breath(18.91,.71,.128,.05,False,.1,.22)
    snap(19.795,.382,-.1,1.09)
    cloth(19.81,.21,.223,.08,.73)
    throat(19.89,.48,.11,.03,[124,102,84,82],.42,1.05)
    shudder(20.48,1.56,.167,.24,1.11)
    cloth(20.53,1.29,.173,-.16,1.09)
    shudder(21.07,.86,.109,-.49,1.17,True)
    bow(20.67,1.86,[612,622.25,675,796],.071,-.48,.83,1.29,.074)
    bow(20.84,1.69,[658,659,732,863],.054,.44,.71,1.22,.06)
    whoosh(21.77,1.02,.29)
    snap(22.487,.223,0,.12)
    clap(22.68,.613,-.19,1.03)
    slam(23.30,.56,0,.819)
    applause(23.299,27.168,.088,82)
    for at in (23.414,23.865,24.51,24.962,25.29,26.08,26.49,26.762,27.055):
        clap(at,.268,rand(-.89,.89),.57)
    # The closest pairs keep their own expressive half-time meter.
    for start,spacing,pan0 in ((23.68,.419,-.82),(24.35,.335,.65),(25.04,.278,-.49)):
        for j in range(int((27.16-start)/spacing)):
            clap(start+spacing*j+rand(-.037,.037),rand(.21,.31),pan0,.57)
    bow(23.28,3.94,[41.2,41.2,42,43.66],.184,-.11,.47,.17,.076)
    bow(23.44,3.78,[82.4,86,102,103.8],.106,.35,.76,.55,.052)
    bow(23.61,3.64,[207.6,219,228,247],.087,-.34,.68,1.11,.11)
    bow(24.46,2.78,[311,311,332,358,409],.113,.55,.74,1.73,.068)
    for i in range(16):
        at = rand(26.31,27.09)
        snap(at,rand(.073,.193),rand(-.93,.93),.55)
    shudder(26.19,.9,.31,.51,.51)
    shudder(26.27,.94,.37,-.49,.56,True)
    snap(27.139,.52,0,.51)
    breath(27.38,.61,.231,.04,True,.17,.74)
    throat(27.55,1.11,.112,-.26,[67,64,79,95,131],.42,.94)
    chime(28.77,CALL[0],.169,.31,1.08,.067,True)

def panic():
    whoosh(28.4,.63,.38,.52)
    slam(28.761,.59,.22,.72)
    for i in range(13):
        at = 28.78+i*.32
        step(at,rand(.39,.478),(-1)**i*.24,1.9)
        if i%2:
            cloth(at-.11,.35,.198,-.51,.25)
    for i in range(5):
        breath(28.79+i*.814,.354,.338,.16,True,.17,.87)
        breath(29.16+i*.814,.418,.352,-.11,False,.21,.91)
    for i,at in enumerate((29.48,30.97)):
        shudder(at-.169,.418,.216,(-1)**i*.63,.52,True)
        slam(at,.46,(-1)**i*.39,.59,.79)
        snap(at+.032,.28,(-1)**i*.59,.47)
    for i in range(6):
        f = 41.2*2**i
        p = (-1)**i*.58
        bow(28.59+.17*i,4.28-.17*i,[f,f*1.018,f*1.16,f*1.25],.26/(1+.73*i),p,.6,.43+i*.31,.075)
    throat(30.16,2.41,.21,-.25,[128,169,165,234,277,352],.81,.83)
    whoosh(32.27,.78,.45)
    slam(32.792,.92,.04,.6,1.2)
    snap(32.809,.477,-.18,.58)
    for _ in range(19):
        at = rand(32.83,33.37)
        t = clock(.328)
        x = tap(t,rand(1560,5100),rand(.018,.075))+.48*noise(t)*np.exp(-t/.018)
        play(at,peak(edge(x)),rand(.019,.112),rand(-.92,.92),.72)
    breath(33.22,.55,.194,.12,True,.096,.31)
    breath(33.858,.82,.159,-.13,False,.13,.43)
    breath(34.93,.648,.174,.11,True,.14,.45)
    shudder(34.18,.414,.094,-.49,.58)
    shudder(35.31,.48,.076,.5,.81,True)
    for i in range(4):
        snap(35.46+i*.052,.048,.42,.53)
    clap(36.1,.156,-.06,.73)

def final_call():
    whoosh(36.473,.6,.55,0,.53)
    slam(36.735,.84,0,.54)
    snap(36.791,.482,-.27,.41)
    cloth(36.71,.66,.392,.35,.47)
    throat(36.727,.94,.447,.14,[71,56,87,68,83],.62,.41)
    bow(36.727,1.934,[49,40.2,37,43.6],.343,0,.63,.082,.048)
    bow(36.787,1.87,[207.6,221,241,329.63],.19,.37,.71,.31,.059)
    bow(36.853,1.79,[294,301,329,311.1],.164,-.37,.69,.32,.056)
    snap(37.631,.536,.11,.41)
    snap(37.679,.398,-.38,.49)
    throat(37.644,1.08,.539,0,[498,472,450,421,478,505,457],.81,.49)
    throat(37.667,1.031,.439,.35,[163,141,146,129,116,103],.71,.51)
    throat(37.681,.99,.365,-.44,[782,726,790,765,719,676],.61,.69)
    # An inhaled whistle tearing above the two larynx registers.
    t = clock(1.021)
    f = env(t,0,835,.08,1071,.26,1044,.39,1072,.62,926,.79,970,1,945)
    f *= 1+.019*sweep(t,39)+.009*sweep(t,118)
    y = tone(f)+.47*tone(f*2.027)+.34*band(noise(t),1400,7900)
    play(37.651,peak(y*shaped(t,.062,.027)),.356,-.08,.56)
    throat(37.613,1.13,.4,-.13,[58,84,97,98,92,87,104],.49,.36)
    snap(38.603,.773,-.08,.21)
    slam(38.637,.932,.02,.18)
    # The title receives a ghost of the audience, heard through the doors.
    applause(39.006,40.64,.021,26)
    for at,vol in ((39.18,.083),(39.58,.069),(39.98,.046),(40.53,.038)):
        clap(at,vol,.44,1.25)
    for i,at in enumerate((39.08,39.79,40.72)):
        chime(at,CALL[i],.143-.015*i,-.27,.79,.033+.012*i)

def master():
    t = clock(DURATION)
    # Abrupt occlusions follow the lighting desk and a hard film cut.
    doors = env(t,0,1,22.487,1,22.523,.14,22.659,.14,22.673,1,27.159,1,
                27.215,.178,27.356,.178,27.402,1,32.96,1,33.15,.33,33.34,.78,
                36.64,.78,36.70,1,38.654,1,38.712,.013,38.99,.013,39.075,1,
                39.61,.94,40.3,.77,41.54,.43,42,0)
    stereo = np.stack([filter_band((mix[i]+.56*hall(i))*doors,28,18400) for i in range(2)])
    # A stereo-linked, soft-knee lookahead gain stage leaves the quiet
    # breaths quiet while keeping the brief close attacks in check.
    stereo *= 1.17
    maximum = np.max(abs(stereo),axis=0)
    hold = ndimage.maximum_filter1d(maximum,size=round(.044*RATE))
    gain = 1/np.maximum(1,hold/.896)**.78
    gain = ndimage.uniform_filter1d(gain,round(.011*RATE))
    stereo = .888*np.tanh(stereo*gain/.888)
    print('Peak dBFS',round(20*np.log10(np.amax(abs(stereo))),2))
    print('RMS by second (dBFS)', np.round(10*np.log10(np.mean(stereo.reshape(2,-1,RATE)**2,axis=(0,2))),1))
    stereo = stereo.T + (rng.random((N,2))-rng.random((N,2)))/32768.
    wavfile.write(Path(__file__).with_name('mix.wav'),RATE,np.int16(np.round(stereo*32767)))

if __name__=='__main__':
    atmosphere()
    entrance()
    clockwork()
    bow_and_turn()
    panic()
    final_call()
    master()
