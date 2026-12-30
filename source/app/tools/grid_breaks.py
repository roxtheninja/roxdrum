#!/usr/bin/env python3
"""The breaks on their sixteenths: samples/breaks/*.wav -> samples/breaks/grid/*.wav (22050 Hz, mono). Every hit is moved to 40 samples after
its sixteenth; the tail before it is made longer or shorter with one crossfade. Run by hand when a break changes (numpy, scipy, ffmpeg)."""
import pathlib, subprocess, wave
import numpy as np
from scipy.signal import butter, sosfilt, sosfiltfilt

ROOT = pathlib.Path(__file__).resolve().parents[2] / "samples"
B=[("JUPITER","breaks/Frantic_180.wav",32),("MARS","breaks/Flower_Gated_161.wav",32),("VENUS","breaks/Amen_Remake_120.wav",16),("SATURN","breaks/Amen_Bar_Dolfeus_137.wav",16),("NEPTUNE","breaks/Obsidian_168.wav",32),("URANUS","breaks/Stunn18_189.wav",32)]
def load(f):
    return np.frombuffer(subprocess.run(['ffmpeg','-v','quiet','-i',str(ROOT/f),'-ac','1','-ar','22050','-f','s16le','-'],capture_output=True).stdout,'<i2').astype(float)/32768
ST={"JUPITER":[0,2,4,5,6,8,10,12,13,14,16,18,20,22,24,26,28,30,31],"MARS":[0,2,4,6,8,9,10,12,14,16,18,20,22,24,25,26,28,30],
"VENUS":[0,2,4,7,8,9,10,11,12,15],"SATURN":[0,2,4,6,7,8,9,10,11,12,14,15],
"NEPTUNE":[0,2,4,6,7,8,9,10,12,13,14,15,16,18,20,22,23,24,26,28,30,31],"URANUS":[0,2,4,6,9,10,12,13,14,15,16,19,21,22,25,26,29,30]}
def flux(x):
    n=len(x); y=np.tile(x,3); f=0
    for lo,hi,w in((50,180,.6),(200,1500,1),(2500,9000,1)):
        z=sosfilt(butter(2,[lo,hi],'band',fs=22050,output='sos'),y); e=np.cumsum(np.r_[0,z*z])
        W=66; i=np.arange(n,2*n)
        post=np.sqrt((e[i+W]-e[i])/W); pre=np.sqrt((e[i]-e[i-3*W])/(3*W)); pk=post.max()
        f=f+w*(np.log(post+.03*pk)-np.log(pre+.03*pk))*np.sqrt(post/pk)
    return f
def marks(n,x,st):
    src=len(x)/st; f=flux(x); r=[]
    for s in ST[n]:
        i=np.arange(int((s-.16)*src),int((s+.47)*src)); v=f[i%len(x)]; m=int(np.argmax(v)); a=max(0,m-int(.022*22050)); w=v[a:m+1]
        pk=[j for j in range(1,len(w)-1) if w[j]>=.55*v[m] and w[j]>=w[max(0,j-20):j+21].max()]; k=i[a+pk[0]] if pk else i[m]
        # foot of the rise
        r.append((s,int(k),float(v.max())))
    return r
T=40; PRE=30
def seg(y,P,D):          # y: P samples and what follows; to D
    d=P-D
    if d==0: return y[:P].copy()
    A=int(min(.035*22050,.4*min(P,D))); X=min(256,int(.25*min(P,D)))
    best=None
    lo=A if d>0 else A-d; hi=min(D,P)-X
    if lo>hi: lo=max(0,min(lo,hi)); lo=max(lo,-d)
    for c in range(lo,max(lo+1,hi)):
        a=y[c:c+X]; b=y[c+d:c+d+X]
        den=np.sqrt((a@a)*(b@b))+1e-6; q=(a@b)/den-.25*np.sqrt((a@a)/X)/.1*0
        if best is None or q>best[0]: best=(q,c)
    q,c=best; w=np.linspace(0,1,X)
    o=np.r_[y[:c],y[c:c+X]*(1-w)+y[c+d:c+d+X]*w,y[c+d+X:P]]
    assert len(o)==D,(len(o),D); return o,q
def declick(x):
    # ticks of the gate: a few samples far above what is round them
    h=abs(sosfiltfilt(butter(2,5000,'high',fs=22050,output='sos'),x)); x=x.copy(); src=len(x)/32; g=[]
    for p in(2.6,8.6,13.4,18.6,24.6,29.85):
        i0=int((p-.12)*src); i=i0+int(np.argmax(h[i0:i0+int(.24*src)])); lv=np.median(h[i-300:i+300])
        if h[i]>8*lv: g.append((i,i)); x[i-10:i+11]=np.linspace(x[i-11],x[i+11],21)
    return x,g
def tight(n,x,st):
    src=len(x)/st; m=marks(n,x,st); N=len(x); y=np.tile(x,3); out=np.zeros(N); qs=[]
    for i,(s,k,v) in enumerate(m):
        s2,k2=(m[i+1][0],m[i+1][1]) if i+1<len(m) else (st+m[0][0],N+m[0][1])
        g=round(s*src)+T-PRE; g2=round(s2*src)+T-PRE
        r=seg(y[N+k-PRE:],k2-k,g2-g); 
        if isinstance(r,tuple): qs.append(round(r[1],2)); r=r[0]
        out[np.arange(g,g2)%N]=r
    return out,qs
if __name__ == "__main__":
    (ROOT / "breaks/grid").mkdir(exist_ok=True)
    for n, f, st in B:
        x = load(f)
        if n == "MARS": x, _ = declick(x)
        o, _ = tight(n, x, st)
        w = wave.open(str(ROOT / "breaks/grid" / f.split("/")[1]), "wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050)
        w.writeframes((np.clip(o, -1, 1) * 32767).astype("<i2").tobytes()); w.close()
