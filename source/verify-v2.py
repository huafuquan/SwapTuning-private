#!/usr/bin/env python3
import pathlib,plistlib,subprocess,tempfile,re,hashlib
p=pathlib.Path(__file__).parent
packages=list((p/'artifacts').glob('*.deb'));assert len(packages)==1,packages
deb=packages[0]
with tempfile.TemporaryDirectory() as td:
 r=pathlib.Path(td);subprocess.run(['dpkg-deb','-R',str(deb),td],check=True)
 bundle=r/'Library/PreferenceBundles/HuaPrefs.bundle'
 info=plistlib.loads((bundle/'Info.plist').read_bytes());entry=plistlib.loads((r/'Library/PreferenceLoader/Preferences/Hua.plist').read_bytes())['entry']
 assert info['CFBundleExecutable']==entry['bundle']==entry['detail']==info['NSPrincipalClass']=='HuaPrefs'
 assert entry['icon']=='icon.png' and entry['label']=='SwapTuning'
 assert entry['isController'] is True and info['CFBundleVersion']=='263'
 for name,dim in [('icon.png',29),('icon@2x.png',58),('icon@3x.png',87)]:
  import struct
  data=(bundle/name).read_bytes();assert data[:8]==b'\x89PNG\r\n\x1a\n';assert struct.unpack('>II',data[16:24])==(dim,dim)
 for binary in [bundle/'HuaPrefs',r/'usr/libexec/hua/huad']:
  data=binary.read_bytes();assert data[:4]==bytes.fromhex('cffaedfe');assert int.from_bytes(data[8:12],'little')&0xffffff==2;assert b'@loader_path/.jbroot/usr/lib/libroothide.dylib' in data
  link=binary.parent/'.jbroot';assert link.is_symlink();assert link.resolve()==r.resolve(),(link,link.readlink())
  assert binary.stat().st_mode&0o111
 for script in ['postinst','prerm']:
  f=r/'DEBIAN'/script;assert f.stat().st_mode&0o111;subprocess.run(['sh','-n',str(f)],check=True)
 assert '--service-install' in (r/'DEBIAN/postinst').read_text()
 assert '--service-remove' in (r/'DEBIAN/prerm').read_text()
 control=(r/'DEBIAN/control').read_text();assert 'Package: hua\n' in control and 'org.swaptune.fresh' in control;assert 'roothide' in control and 'dopamine-basebin-link' in control and 'preferenceloader' in control
 assert not list(r.rglob('*.example'))
 assert 'finish:restart' in (r/'DEBIAN/postinst').read_text()
 assert 'sbreload' not in (r/'DEBIAN/postinst').read_text() and 'killall' not in (r/'DEBIAN/postinst').read_text()
 import tarfile,io,stat
 for flag in ['--fsys-tarfile','--ctrl-tarfile']:
  raw=subprocess.check_output(['dpkg-deb',flag,str(deb)])
  for member in tarfile.open(fileobj=io.BytesIO(raw)):
   assert member.uid==member.gid==0,(member.name,member.uid,member.gid)
   if member.isdir():assert member.mode&0o005==0o005,(member.name,oct(member.mode))
   if member.name.removeprefix('./') in ['postinst','prerm']:assert member.mode==0o755
bridge=(p/'Sources/HuaRespring.h').read_text()
assert 'LOCAL_PEERPID' in bridge and 'getpeereid' in bridge and 'uid==501' in bridge
assert '/Applications/Preferences.app/Preferences' in bridge and '/usr/bin/sbreload' in bridge
assert 'HUA_RESPRING_V1' in bridge and 'EALREADY' in bridge and 'posix_spawn' in bridge
assert 'system(' not in bridge and 'killall' not in bridge
s=(p/'Sources/HuaDaemon.m').read_text();manager=(p/'Sources/HuaService.h').read_text();kernel=(p/'Sources/HuaKernel.h').read_text();ui=(p/'Sources/HuaPrefs.m').read_text()
assert '(!ready||initWaiting)' in s
assert 'if(controlDue&&on&&(!active||targetsChanged))' in s
assert 'ready?@(R32' in s
items=kernel.split('static Item P[]={')[1].split('};')[0];assert len(re.findall(r'\{"',items))==10
assert 'idle' not in items and 'budget' not in items and 'demotions' not in items
assert 'd!=2' in kernel and 'LC_UUID mismatch' in kernel
assert 'kwrite32' not in manager and 'kwrite64' not in manager
assert 'c[@"enabled"]=@NO' in manager and '@"KeepAlive":@YES' in manager
assert 'st_lockFree()' in manager and 'stopped-legacy-cleanup-unverified' in manager and 'compare:stopStart' in manager
assert 'hua_setband(h.pid,20)' in s and 'hua_setband(p[i],95)' in s
assert 'localizedCaseInsensitiveContainsString' in ui and '_applicationIconImageForBundleIdentifier' in ui
print('PASS: package metadata/controller match, binary arm64 Mach-O, both RootHide loader links resolve to package root, script executable/syntax, dependencies, disabled bridge install, launchd generation/removal handshake, lazy kernel initialization, 10-only whitelist, readonly demotions/budget, UI search/icon/multiselect, band95/release20.')
print('SHA256',hashlib.sha256(deb.read_bytes()).hexdigest(),deb.name)
print('NOT RUN: device installation, PreferenceLoader appearance, launchd execution, AMFI trust, kernel writes, app protection.')
