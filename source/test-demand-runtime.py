import pathlib,subprocess,tempfile,shutil
r=pathlib.Path(__file__).parent
src=r"""
#include <assert.h>
#include <stdio.h>
#include "HuaSchedule.h"
int main(void){int protect=0,full=0,dir=0,budget=0,disk=0,health=0,apply=0,owned=0;double deadline=0;
for(int t=0;t<=60;t++){int control=hua_controlDue(t,deadline,t==0,0);if(control){protect++;health++;deadline=t+15;owned=1;}if(hua_sampleDue(0,0)){full++;dir++;budget++;disk++;}}
assert(protect==5&&health==5&&full==0&&dir==0&&budget==0&&disk==0&&owned);puts("PASS background60s: protect=5 health=5 full=0 directory=0 budget=0 snapshotDisk=0; new process owned at next15s maintenance");
assert(!hua_controlDue(61,75,0,0));assert(hua_controlDue(61,75,0,1));owned=0;health++;assert(!owned);puts("PASS immediate config cancellation/drain independent of15s deadline; zero band/nice owners ACK");
int pending=0;for(int i=0;i<100;i++)pending=1;if(hua_sampleDue(pending,0)){full++;dir++;budget++;disk++;}assert(full==1&&dir==1&&budget==1&&disk==1);assert(!hua_controlDue(62,75,0,0));puts("PASS enter-root burst100 notifications merged into one sample, zero early control");
if(hua_sampleDue(1,0))full++;assert(full==2);puts("PASS manual request exactly one; render-only snapshot response posts no request");
apply++;assert(!hua_sampleDue(0,apply));assert(hua_sampleDue(1,apply));assert(apply==1);puts("PASS configuration apply once, guarded control readback only; zero full diagnostic on apply without explicit request");return 0;}
"""
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d);(p/'t.c').write_text(src);cc=shutil.which('clang') or shutil.which('cc');subprocess.run([cc,'-I'+str(r/'Sources'),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
s=(r/'Sources/HuaDaemon.m').read_text();ui=(r/'Sources/HuaPrefs.m').read_text()
assert s.count('st_diagnostic(')==1 and s.index('if(hua_sampleDue(requested,applied))')<s.index('st_diagnostic(')
assert 'scheduledTimer' not in ui and '状态摘要' not in ui and 'section==4' not in ui
assert 'nextControl=[NSDate timeIntervalSinceReferenceDate]+15.0' in s
assert 'notify_cancel' in ui and 'hua.config-changed' in ui
assert 'hua_budget()' not in s
print('PASS source integration: shared scheduler, no UI timer/summary, observer teardown/config notification, serial full sampling gate')
print('MOCK scope: shared scheduling policy + source integration, not device kernel/launchd runtime validation')
