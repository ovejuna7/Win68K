"""Verify Notepad's disk output independently after two SE/30 boots."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from check_m4 import files, verify, ROOT

original=(ROOT/'out/se30/Win68K.hd').read_bytes()
result=(Path(sys.argv[1])/'Win68K.hd').read_bytes()
c,d=2048*512,18432*512
verify(original[:c]==result[:c] and original[d:]==result[d:],'non-C partition modified')
before,after=files(original[c:d]),files(result[c:d])
verify(after.pop('TEST61.TXT')==b'hello mac\r\nwin68k!', 'expected DOS text after second save')
verify(before==after,'unrelated C: files changed')
# One new 1 KiB cluster. The first version must have been freed.
def allocated(hd):
    fat=hd[c+512:c+33*512]
    return sum(fat[i:i+2]!=b'\0\0' for i in range(0,len(fat),2))
verify(allocated(result)==allocated(original)+1,'lost clusters on replacement')
print('PASS Notepad CRLF contents, FAT mirrors, chain replacement and other files after reboot')
