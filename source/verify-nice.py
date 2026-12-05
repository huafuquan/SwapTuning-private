from pathlib import Path
import hashlib,plistlib
p=Path(__file__).parent
for line in (p/'SOURCE-SHA256SUMS').read_text().splitlines():
 digest,name=line.split('  ',1);assert hashlib.sha256((p/name).read_bytes()).hexdigest()==digest,name
s=(p/'Sources/HuaDaemon.m').read_text();n=(p/'Sources/HuaNice.h').read_text();ui=(p/'Sources/HuaPrefs.m').read_text();status=(p/'Sources/HuaStatusUI.h').read_text()
assert 'if(controlDue){if(on)hua_protect' in s
assert 'for(NSString *k in st_nice.allKeys)st_niceRelease(k,errors)' in s
assert 'setpriority(PRIO_PROCESS,h.pid,-20)' in n
assert 'errno=0;int v=getpriority' in n
for function in ['st_niceSnapshot(HuaHeld','st_niceSnapshotPID(pid_t','st_nicePendingSnapshot(void)']:
 tail=n.split(function,1)[1];body=tail.split('\n}',1)[0];assert 'setpriority(' not in body and 'st_niceRelease(' not in body and 'st_niceMaintain(' not in body
assert 'setpriority(' not in ui+status
assert 'st_homeProtectionSummary(sample,self.config)' in ui and 'st_copyDiagnostic(raw,self.rows)' in ui
assert '%@/%@ band 95·%@/%@ nice -20%@%@' in status
assert '最近检测 %@ · 历史快照，非实时内核状态。保护维护15秒' not in ui
assert 'numberOfLines=0' in ui and 'rowHeight=UITableViewAutomaticDimension' in ui
assert 'niceRecords' in status and 'modifiedByService' in status and 'original' in status
assert 'Version: 2.6.5' in (p/'control').read_text()
i=plistlib.loads((p/'Resources/Info.plist').read_bytes());assert i['CFBundleIdentifier']=='hua.SwapTuning' and i['CFBundleVersion']=='26500'
print('PASS source manifest, independent nice cleanup, diagnostic zero-write call boundary, actual-value UI, multiline adaptive cells, version and persistent preference identity')
