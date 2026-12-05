// Control ACK validation, shared verbatim by installer and host tests.
static BOOL hua_ackFresh(NSDictionary *s,NSString *key,NSDate *start){
 if(![s isKindOfClass:NSDictionary.class])return NO;
 id d=s[key];return [d isKindOfClass:NSDate.class]&&[d compare:start]!=NSOrderedAscending&&[d timeIntervalSinceNow]<=1.0;
}
static BOOL hua_ackClean(NSDictionary *s){
 if(![s isKindOfClass:NSDictionary.class])return NO;
 for(NSString *key in @[@"active",@"heldProcesses",@"nicePendingRecords"]){
  id v=s[key];if(![v isKindOfClass:NSNumber.class]||[v doubleValue]!=0.0)return NO;
 }
 return YES;
}
