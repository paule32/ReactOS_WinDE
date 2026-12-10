"""Deterministic three-second stereo test WAV, no third-party assets."""
import struct
import wave
from pathlib import Path

def write_sample(path):
    path=Path(path);path.parent.mkdir(parents=True,exist_ok=True)
    rate=48000
    with wave.open(str(path),'wb') as out:
        out.setparams((2,2,rate,0,'NONE','not compressed'))
        samples=bytearray()
        for i in range(rate*3):
            segment=i//rate; pos=i%rate
            env=min(pos,rate-1-pos,480)
            v=(3600 if (pos*440)%rate<rate//2 else -3600)*env//480
            samples.extend(struct.pack('<hh',v if segment!=1 else 0,v if segment!=0 else 0))
        out.writeframes(samples)
    return path
if __name__=='__main__':
    import sys
    print(write_sample(sys.argv[1] if len(sys.argv)>1 else 'dist/TONE189.WAV'))
