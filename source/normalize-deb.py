from pathlib import Path
import io,tarfile
p=next(Path('packages').glob('*.deb'));b=p.read_bytes();assert b[:8]==b'!<arch>\n';o=8;out=bytearray(b[:8])
while o<len(b):
 h=b[o:o+60];size=int(h[48:58]);d=b[o+60:o+60+size];name=h[:16].decode().strip().rstrip('/');o+=60+size+(size%2)
 if name.startswith(('control.tar','data.tar')):
  t=tarfile.open(fileobj=io.BytesIO(d));dest=io.BytesIO();mode='w:gz' if name.endswith('.gz') else 'w:xz' if name.endswith('.xz') else 'w:bz2' if name.endswith('.bz2') else 'w'
  with tarfile.open(fileobj=dest,mode=mode) as q:
   for m in t:
    m.uid=m.gid=0;m.uname=m.gname='root'
    if m.name.removeprefix('./') in ('postinst','prerm'):m.mode=0o755
    q.addfile(m,t.extractfile(m) if m.isfile() else None)
  d=dest.getvalue()
  if name.endswith('.lzma'):
   import lzma
   d=lzma.compress(d,format=lzma.FORMAT_ALONE)
 hdr=f'{name+"/":<16}{0:<12}{0:<6}{0:<6}{"100644":<8}{len(d):<10}`\n'.encode();assert len(hdr)==60
 out+=hdr+d+(b'\n' if len(d)%2 else b'')
p.write_bytes(out);print('Normalized deb tar uid/gid=0; binary bytes unchanged:',p)
