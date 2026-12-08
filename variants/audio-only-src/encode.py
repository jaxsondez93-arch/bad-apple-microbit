#!/usr/bin/env python3
import hashlib, json, subprocess, sys
from pathlib import Path
RATE=5800
TOP=138
PERIODS=20
BUDGET=0x7e000
SOURCE_SHA='d8339642fd3303a0c4971e1564515e82f69ef61b700ce17b681debb19404c23a'
def ff(*args): return subprocess.check_output(['ffmpeg','-nostdin','-hide_banner','-loglevel','error',*args,'-y','pipe:1'])
def main(source,out):
    actual=hashlib.sha256(source.read_bytes()).hexdigest()
    if actual!=SOURCE_SHA: raise SystemExit(f'unexpected source SHA256: {actual}')
    # Source 48 kHz; trim known trailing silence only, while retaining original timeline.
    pcm=ff('-i',str(source),'-map','0:a:0','-ac','1','-af',f'highpass=f=180,lowpass=f=2600,acompressor=threshold=0.12:ratio=3:makeup=3,alimiter=limit=0.98:level=0:latency=1,aresample={RATE}','-t','217.476','-f','s16le')
    samples=memoryview(pcm).cast('h'); n=round(232.129887*RATE)
    # 3-bit adaptive differential quantization, same decoder used by firmware.
    data=bytearray((3*n+7)//8+1); level=0; step=128
    for i in range(n):
        target=samples[i] if i<len(samples) else 0
        level-=level//256
        diff=target-level; mag=min(3,2*abs(diff)//step); code=(4 if diff<0 else 0)|mag
        delta=step*(2*mag+1)//4; level+=-delta if code&4 else delta
        level=max(-32768,min(32767,level)); step=max(32,min(16384,step*(224,248,296,384)[mag]//256))
        bit=i*3; b,s=divmod(bit,8); data[b]|=(code<<s)&255; data[b+1]|=code>>(8-s)
    if len(data)>BUDGET: raise SystemExit(f'audio exceeds partition: {len(data)}')
    out.mkdir(parents=True,exist_ok=True); (out/'audio.bin').write_bytes(data)
    (out/'media.h').write_text(f'#define PWM_TOP {TOP}u\n#define PWM_PERIODS {PERIODS}u\n#define SAMPLE_COUNT {n}u\n#define AUDIO_SIZE {len(data)}u\n#define DURATION_US 232129887u\n')
    meta={'sample_rate':RATE,'samples':n,'encoded_bytes':len(data),'duration_seconds':n/RATE,'source_sha256':actual,'audio_sha256':hashlib.sha256(data).hexdigest()}
    (out/'media.json').write_text(json.dumps(meta,indent=2)+'\n')
    print(json.dumps(meta,indent=2))
if __name__=='__main__': main(Path(sys.argv[1]),Path(sys.argv[2]))
