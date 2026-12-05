// XNU 8792.61.2 bsd/sys/kern_memorystatus.h: priority_entry_t size 24,
// state is memorystatus_build_state(), NOT raw p_memstat_state or task flags.
// kMemorystatusFrozen=0x02, Suspended=0x01, WasThawed=0x04.
// Frozen remains set after resume: means some state on disk, NOT currently suspended.
_Static_assert(sizeof(HuaPriority)==24,"memorystatus priority ABI");
static NSString *st_frozenLabel(BOOL stable,int rc,uint32_t state){
 if(!stable||rc<0)return @"未知";
 if(state&0x02)return (state&0x01)?@"已冻结标志 · 已挂起":@"已冻结标志 · 非挂起（可能已恢复）";
 return (state&0x01)?@"已挂起 · 未冻结":@"未冻结 · 非挂起";
}
static NSDictionary *st_freezeApps(NSArray *selected){
 if(![selected isKindOfClass:NSArray.class])selected=@[];
 NSMutableArray *apps=[NSMutableArray array];
 // No scan at all without an explicitly selected read-only diagnostic target.
 int n=selected.count?proc_listallpids(NULL,0):0;
 pid_t *p=n>0?calloc((size_t)n+128,sizeof(pid_t)):NULL;
 int count=p?proc_listallpids(p,(n+128)*(int)sizeof(pid_t)):-1;
 BOOL enumerated=p&&count>=0&&count<=n+128;
 if(!enumerated)count=0;
 for(id bid in selected){if(![bid isKindOfClass:NSString.class])continue;NSMutableArray *rows=[NSMutableArray array];
  for(int i=0;i<count;i++){char path[PROC_PIDPATHINFO_MAXSIZE]={0};if(proc_pidpath(p[i],path,sizeof(path))<=0)continue;
   NSDictionary *target=hua_targetForPath(@(path));if(![bid isEqual:target[@"bundleID"]])continue;
   NSString *identity=hua_identityForPID(p[i]);HuaPriority entry={0};errno=0;
   int rc=memorystatus_control(1,p[i],0,&entry,sizeof(entry));int e=rc<0?errno:0;
   // XNU memorystatus_cmd_get_priority_list returns list_size=24 for one PID.
   BOOL stable=identity&&[identity isEqual:hua_identityForPID(p[i])];BOOL known=stable&&rc==(int)sizeof(entry)&&entry.pid==p[i];
   [rows addObject:@{@"pid":@(p[i]),@"identityVerified":@(stable),@"queryReturn":@(rc),@"errno":@(e),@"stateBits":known?@(entry.state):@"unknown",@"frozen":known?@((entry.state&2)!=0):@"unknown",@"suspended":known?@((entry.state&1)!=0):@"unknown",@"band":known?@(entry.priority):@"unknown",@"state":st_frozenLabel(known,known?0:-1,entry.state),@"checkedAt":[NSDate date]}];
  }
  [apps addObject:@{@"bundleID":bid,@"processes":rows,@"running":enumerated?@(rows.count>0):@"unknown",@"state":rows.count?@"参见逐进程采样":enumerated?@"未运行":@"枚举失败 / 未知"}];
 }
 free(p);return @{@"apps":apps,@"checkedAt":[NSDate date],@"readOnly":@YES,@"source":@"memorystatus_control GET_PRIORITY_LIST(1), per-PID, 24-byte ABI; kMemorystatusFrozen 0x02 / Suspended 0x01",@"limitation":@"冻结标志代表仍有状态在磁盘，恢复运行后可保留；不是当前持续冻结、后台保活或快切保证。未知/权限失败不作未冻结。仅设置进入或手动刷新采样；后台时长未知。诊断选择不加入保护；保护band95可能超过候选band40。"};
}
