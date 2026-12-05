// Read-only evidence. Never uses jbroot for the real system swap directory.
#include <dirent.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <errno.h>
#include <limits.h>
static NSDictionary *hua_budget(void){
 const char *key="kern.memorystatus_freeze_budget_pages_remaining";
 int mib[CTL_MAXNAME];size_t count=CTL_MAXNAME;errno=0;int mr=sysctlnametomib(key,mib,&count);int me=mr?errno:0;
 NSMutableDictionary *d=[@{@"name":@(key),@"mibReturn":@(mr),@"mibErrno":@(me),@"value":@"unknown",@"expectedWidths":@[@4,@8]} mutableCopy];
 if(!mr){int query[CTL_MAXNAME+2]={0,4};memcpy(query+2,mib,count*sizeof(int));unsigned char info[1024]={0};size_t sz=sizeof(info);errno=0;int rc=sysctl(query,(u_int)count+2,info,&sz,NULL,0);int e=rc?errno:0;d[@"oidFormatReturn"]=@(rc);d[@"oidFormatErrno"]=@(e);d[@"oidFormatSize"]=@(sz);if(!rc&&sz>=sizeof(unsigned)){unsigned kind=0;memcpy(&kind,info,sizeof(kind));d[@"oidKind"]=@(kind);d[@"oidType"]=@(kind&CTLTYPE);if(sz>sizeof(unsigned)){info[sizeof(info)-1]=0;d[@"oidFormat"]=[NSString stringWithUTF8String:(char*)info+sizeof(unsigned)]?:@"invalid UTF8";}}}
 size_t required=0;errno=0;int qr=sysctlbyname(key,NULL,&required,NULL,0);int qe=qr?errno:0;d[@"sizeQueryReturn"]=@(qr);d[@"sizeQueryErrno"]=@(qe);d[@"requiredSize"]=@(required);
 unsigned char bytes[16]={0};size_t length=sizeof(bytes);errno=0;int rc=sysctlbyname(key,bytes,&length,NULL,0);int e=rc?errno:0;d[@"readReturn"]=@(rc);d[@"readErrno"]=@(e);d[@"bufferSize"]=@(sizeof(bytes));d[@"returnedSize"]=@(length);
 // Width and type must agree. Never turn unavailable or unparsed bytes into zero.
 unsigned type=[d[@"oidType"] unsignedIntValue];NSString *format=d[@"oidFormat"]?:@"";BOOL signedValue=![format isEqual:@"Q"]&&![format isEqual:@"IU"]&&![format hasPrefix:@"U"];
 if(!rc&&(length==4||length==8)){
  BOOL known=type==CTLTYPE_INT||type==CTLTYPE_QUAD;
  BOOL widthOK=type==CTLTYPE_INT?length==4:length==8;
  if(known&&widthOK){uint64_t v=0;memcpy(&v,bytes,length);d[@"value"]=signedValue?(length==4?@((int32_t)v):@((int64_t)v)):@(v);d[@"state"]=[d[@"value"] longLongValue]==0?@"success: real zero":@"success: nonzero";}
  else d[@"state"]=@"parse failed: unavailable/unsupported OID type or width mismatch";
 }else d[@"state"]=rc?@"sysctl read failed":@"parse failed: unexpected returned size";
 return d;
}
static NSDictionary *hua_counts(BOOL ready){return ready?@{@"config":@(R32(B+0x3333180)),@"actualfiles":@(R32(B+0x3333184)),@"time":[NSDate date]}:@{@"config":@"unknown",@"actualfiles":@"unknown",@"time":[NSDate date]};}
static NSDictionary *hua_swapfiles(void){
 NSMutableDictionary *result=[@{@"path":@"/private/var/vm",@"root":@"real system path, not jbroot",@"begin":[NSDate date]} mutableCopy];
 char resolved[PATH_MAX]={0};errno=0;if(realpath("/private/var/vm",resolved))result[@"resolvedPath"]=@(resolved);else result[@"realpathErrno"]=@(errno);
 errno=0;DIR *dir=opendir("/private/var/vm");if(!dir){result[@"state"]=@"failed to access real system swap directory";result[@"errno"]=@(errno);result[@"files"]=@[];result[@"end"]=[NSDate date];return result;}
 NSMutableArray *files=[NSMutableArray array];int re=0;NSUInteger visited=0;NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:0.25];for(;;){if(++visited>4096||[deadline timeIntervalSinceNow]<0){re=ETIMEDOUT;break;}errno=0;struct dirent *entry=readdir(dir);if(!entry){re=errno;break;}if(strncmp(entry->d_name,"swapfile",8))continue;struct stat st={0};errno=0;int rc=fstatat(dirfd(dir),entry->d_name,&st,AT_SYMLINK_NOFOLLOW);int e=rc?errno:0;
 NSMutableDictionary *f=[@{@"name":@(entry->d_name),@"statReturn":@(rc),@"errno":@(e)} mutableCopy];if(!rc){f[@"sizeBytes"]=@(st.st_size);f[@"regularFile"]=@(S_ISREG(st.st_mode));f[@"device"]=@(st.st_dev);f[@"inode"]=@(st.st_ino);}[files addObject:f];}
 errno=0;int cr=closedir(dir),ce=cr?errno:0;result[@"files"]=files;result[@"directoryEntryCount"]=@(files.count);result[@"readdirErrno"]=@(re);result[@"closedirErrno"]=@(ce);result[@"state"]=(re||ce)?@"directory enumeration incomplete":@"directory enumeration succeeded";result[@"end"]=[NSDate date];result[@"interpretation"]=@"Directory entries are not active kernel swapfile count; no equality assumption. No access failure is represented as zero.";return result;
}
