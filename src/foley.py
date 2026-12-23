"""Synthesize studio-style game foley. Requires NumPy. All sound sources are generated here."""
from pathlib import Path
import wave
import numpy as np
folder=Path(__file__).resolve().parents[1]/'UE'/'Content'/'CampusData'
rate=48000
def produce(index):
    rng=np.random.default_rng(82791+index)
    n=int(rate*(.43 if index==2 else .74 if index==4 else .29))
    t=np.arange(n)/rate
    f=np.fft.rfftfreq(n,1./rate)
    out=np.zeros(n)
    def noise(hz,width):
        y=np.exp(-.5*((f-hz)/width)**2)
        s=np.fft.irfft(np.fft.rfft(rng.normal(size=n))*y,n=n)
        return s/max(s.std(),1e-9)
    def hit(offset,decay,attack=.001):
        local=np.maximum(0.,t-offset)
        return (1-np.exp(-local/attack))*np.exp(-local/decay)
    if index==4:
        out+=.6*noise(178,105)*hit(.0,.204,.10)
        out+=.22*noise(910,640)*hit(.087,.16,.12)
        out+=.07*noise(2660,1450)*hit(.13,.17,.14)
    elif index==3:
        out+=.51*noise(320,172)*hit(.003,.045,.005)
        out+=.4*noise(1800,730)*hit(.014,.035,.004)
        out+=.22*noise(3460,1089)*hit(.030,.04,.008)
        out+=.31*noise(106,50)*hit(.023,.063)
    else:
        weight=1.26 if index==2 else 1.
        stride=rng.uniform(.049,.066)
        for delay,factor in [(.006,1.),(stride,.61),(.091,.16)]:
            f0=108+index*6+rng.uniform(-9,9)
            phi=np.cumsum(2*np.pi*f0*(.69+.73*np.exp(-np.maximum(t-delay,0)*69.))/rate)
            out+=factor*weight*(np.sin(phi)*.78+.45*noise(146,87))*hit(delay,.045*weight,.002)
            out+=factor*noise(432,246)*.36*hit(delay,.032,.0015)
            out+=factor*noise(1610,713)*.26*hit(delay,.010)
        out+=noise(3121,1468)*.085*hit(stride,.047,.014)
        if index==2:out+=noise(79,32)*.72*hit(.016,.096,.006)
    out*=np.minimum(1.,(n-np.arange(n))/1011)
    out=np.tanh(.9*out/max(.1,np.max(np.abs(out))))
    buf=(out*29000.).astype('<i2').tobytes()
    with wave.open(str(folder/f'motion{index}.wav'),'wb') as w:
        w.setparams((1,2,rate,n,'NONE','not compressed'))
        w.writeframes(buf)
    print(index,n,round(20*np.log10(np.std(out)),1))
if __name__=='__main__':
    for i in range(5):produce(i)
