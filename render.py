from pathlib import Path
import zipfile
import sys, os, ctypes as ct, cv2, numpy as np, subprocess, time
from concurrent.futures import ThreadPoolExecutor
os.chdir(Path(__file__).resolve().parent)
cv2.setNumThreads(1)
if not Path('theatre.so').exists() or max(Path(p).stat().st_mtime for p in ['theatre.cpp','puppet.hpp','engine.hpp'])>Path('theatre.so').stat().st_mtime:
    subprocess.run('g++ -std=c++17 -O3 -ffast-math -march=native -fPIC -shared -o theatre.so theatre.cpp'.split(),check=True)
lib=ct.CDLL('./theatre.so')
def asset(filename,flag=cv2.IMREAD_COLOR):
    # Drop a replacement in assets/ to override one of the packaged negatives.
    name='assets/'+filename
    if Path(name).is_file():
        return cv2.imread(name,flag)
    with zipfile.ZipFile('Art.zip') as art:
        return cv2.imdecode(np.frombuffer(art.read(name),dtype=np.uint8),flag)

for i,name in enumerate('foyer house flies mask costume stage chair'.split()):
    data=cv2.cvtColor(asset(name+'.jpg'),cv2.COLOR_BGR2RGB)
    lib.texture(i,ct.c_void_p(data.ctypes.data),data.shape[1],data.shape[0])
W=int(os.environ.get("WIDTH","1920"))
H=W*9//16
def raw(t):
    if 12.5<=t<16.5:
        return cv2.resize(cv2.imread('frames/%03d.jpg'%int(t*24-300)),(W,H),interpolation=cv2.INTER_CUBIC)
    out=np.empty((H,W,3),np.uint8)
    lib.frame(ct.c_float(t),W,H,ct.c_void_p(out.ctypes.data))
    return cv2.cvtColor(out,cv2.COLOR_RGB2BGR)
def preview(t):
    seconds=float(t)
    if not 0<=seconds<42: raise ValueError('Time outside the film')
    n=int(seconds*24)
    if 300<=n<396 and not Path('frames/%03d.jpg'%(n-300)).is_file():
        subprocess.run([sys.executable,'shoot.py',str(n-300),str(n-299)],check=True)
    img=expose(n)
    cv2.imwrite('check/'+str(n)+'.jpg',img,[1,96])
# Post-production. The gain response favours warm incandescent practicals and
# leaves a trace of silver in the darkest parts of the negative.
response=np.arange(256,dtype=np.float32)
def grade(a,b,c,d,e,f):
    return np.interp(response,[0,15,50,120,195,255],[a,b,c,d,e,f])
table=np.column_stack([grade(8,22,60,133,207,248),grade(5,20,56,129,205,251),grade(4,16,52,134,212,254)]).astype(np.uint8).reshape((256,1,3))
title=asset('type.png',0)

def end_card(t):
    q=t-39
    if q<0:return np.zeros((H,W,3),np.uint8)
    s=1+.021*q
    x=int((s-1)*title.shape[1]/2);y=int((s-1)*title.shape[0]/2)
    z=cv2.resize(title[y:1440-y,x:2560-x],(W,H),interpolation=cv2.INTER_AREA)
    e=np.interp(q,[0,.09,.31,1.5,2.35,2.984],[0,1,.79,.91,1,0])
    return cv2.merge([cv2.convertScaleAbs(z,alpha=a*e) for a in (.51,.76,.97)])
def develop(b,n):
    small=cv2.resize(b,(W//5,H//5),interpolation=cv2.INTER_AREA)
    glow=cv2.subtract(small,(126,130,133,0))
    halo=cv2.addWeighted(cv2.GaussianBlur(glow,(0,0),2.8),.43,cv2.GaussianBlur(glow,(0,0),11),.49,0)
    b=cv2.add(b,cv2.resize(halo,(W,H)))
    b=cv2.LUT(b,table)
    # Fine moving silver grain, identical across the three channels
    rng=np.random.default_rng(n+7259)
    noise=rng.integers(0,13,size=(H,W),dtype=np.uint8)
    noise=cv2.GaussianBlur(noise,(3,3),.55)
    b=cv2.addWeighted(b,1,cv2.cvtColor(noise,cv2.COLOR_GRAY2BGR),0.83,-5)
    return b
def expose(n):
    t=n/24
    if t>=38.65:
        b=end_card(t)
    elif 12.5<=t<16.5 or 22.5<=t<23.24:
        b=raw(t)
    else:
        samples=3
        if 9.65<t<10.41 or 19.68<t<19.93 or 23.23<t<26.12: samples=4
        if 28.25<t<33.1 or 36.6<t<38.65 or 16.85<t<17.68 or 26.1<t<27.27: samples=8
        if os.environ.get('QUICK'):samples=1
        b=raw(t)
        for i in range(1,samples):
            # Shutter opens on a frame and closes 0.26 frames later. Keep the cuts hard.
            c=raw(t+.26*i/24/(samples-1))
            b=cv2.addWeighted(b,i/(i+1),c,1/(i+1),0)
    return develop(b,n)

def movie():
    if not Path('mix.wav').exists():subprocess.run([sys.executable,'sound.py'],check=True)
    if not all(Path('frames/%03d.jpg'%i).exists() for i in range(96)):subprocess.run([sys.executable,'shoot.py'],check=True)
    out=os.environ.get("MOVIE","Standing-Ovation.mp4")
    args=['ffmpeg','-v','warning','-y','-f','rawvideo','-pixel_format','bgr24','-video_size',f'{W}x{H}','-framerate','24','-i','-','-i','mix.wav','-c:v','libx264','-threads','4','-preset','medium','-crf','18','-pix_fmt','yuv420p','-vf','scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','256k','-metadata','title=Standing Ovation','-movflags','+faststart',out]
    start=time.time()
    with subprocess.Popen(args,stdin=subprocess.PIPE) as ff, ThreadPoolExecutor(6) as pool:
        for a in range(0,1008,24):
            for pic in pool.map(expose,range(a,a+24)):
                ff.stdin.write(memoryview(pic))
            print(f'{a//24+1} of 42 seconds   {time.time()-start:.2f} s elapsed',flush=True)
        ff.stdin.close()
        if ff.wait():raise RuntimeError('encoding failed')

if __name__=='__main__':
    if len(sys.argv)==1:movie()
    else:
        Path('check').mkdir(exist_ok=True)
        for t in sys.argv[1:]: preview(t)
