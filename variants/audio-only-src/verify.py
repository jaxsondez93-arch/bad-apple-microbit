#!/usr/bin/env python3
import struct,sys
from pathlib import Path
elf=Path(sys.argv[1]).read_bytes(); hextext=Path(sys.argv[2]).read_text(); audio=Path(sys.argv[3]).read_bytes(); header=Path(sys.argv[4]).read_text()
assert ':02000004' in hextext and hextext.rstrip().endswith(':00000001FF')
assert '0x7f000' not in hextext.lower()
assert len(audio)<0x7e000
# Decode PT_LOAD ELF segments and verify application stays below the storage page.
phoff=struct.unpack_from('<I',elf,28)[0]; entsize,count=struct.unpack_from('<HH',elf,42); image={}
for i in range(count):
 p=phoff+i*entsize; typ,off,_,addr,size=struct.unpack_from('<IIIII',elf,p)
 if typ==1 and size:
  assert addr+size<=0x7f000
  image.update({addr+j:elf[off+j] for j in range(size)})
# Required Cortex-M fault vectors must be installed and nonzero.
for index in (4,5,6,16+28):
 entry=int.from_bytes(bytes(image[j] for j in range(index*4,index*4+4)),'little')
 assert entry&1 and (entry&~1) in image
assert bytes(image[j] for j in range(0x1000,0x1000+len(audio)))==audio
# Decode every ADPCM nibble-equivalent code; check output isn't silent and spans the timeline.
import re
n=int(re.search(r'SAMPLE_COUNT (\d+)',header).group(1)); level=0; step=128; peak=0; energy=0
for i in range(n):
 bit=i*3; byte,shift=divmod(bit,8); code=((audio[byte]|audio[byte+1]<<8)>>shift)&7; mag=code&3
 delta=step*(1+2*mag)//4; level-=(abs(level)//256)*(-1 if level<0 else 1); level+=-delta if code&4 else delta; level=max(-32768,min(32767,level)); step=max(32,min(16384,step*(224,248,296,384)[mag]//256)); peak=max(peak,abs(level)); energy+=level*level
assert len(audio)==(3*n+7)//8+1 and peak>10000 and energy>0
print(f'flash image ends below 0x7f000; {len(audio)} audio bytes, {n} decoded samples, peak {peak}')
