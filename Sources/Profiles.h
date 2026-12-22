// Store only confirmed display settings. Never bundle a personal EDID.
static NSString *profilePath(void){
#ifdef DISPLAYKIT_TESTS
 return [NSProcessInfo.processInfo.arguments[1] stringByAppendingPathComponent:@"Profiles.plist"];
#else
 return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/DisplayKit/Profiles.plist"];
#endif
}
static NSString *identity(NSData *data){
 if(![data isKindOfClass:NSData.class]||!valid(data))return nil;
 const unsigned char *b=data.bytes;
 uint32_t serial;memcpy(&serial,b+12,4);
 return fmt(@"%04x-%04x-%08x",b[8]*256+b[9],b[11]*256+b[10],serial);
}
static NSDictionary *modeInfo(id m){
 if(!m)return nil;
 return @{@"width":@(CGDisplayModeGetWidth(MODE(m))),@"height":@(CGDisplayModeGetHeight(MODE(m))),
          @"pixelsWide":@(CGDisplayModeGetPixelWidth(MODE(m))),@"pixelsHigh":@(CGDisplayModeGetPixelHeight(MODE(m))),
          @"hz":@(CGDisplayModeGetRefreshRate(MODE(m)))};
}
static BOOL validMode(NSDictionary *m){
 if(![m isKindOfClass:NSDictionary.class])return NO;
 for(NSString *field in @[@"width",@"height",@"pixelsWide",@"pixelsHigh",@"hz"]){
  NSNumber *v=m[field];
  if(![v isKindOfClass:NSNumber.class]||!isfinite(v.doubleValue)||v.doubleValue<0)return NO;
  if(![field isEqual:@"hz"]&&(!v.integerValue||v.doubleValue!=v.integerValue))return NO;
 }
 return YES;
}
static BOOL sameMode(NSDictionary *a,NSDictionary *b){
 if(!validMode(a)||!validMode(b))return NO;
 for(NSString *field in @[@"width",@"height",@"pixelsWide",@"pixelsHigh"])
  if(![a[field] isEqual:b[field]])return NO;
 // Allow clock rounding, but keep 59.94 and 60 Hz distinct. Zero means system-managed.
 double x=[a[@"hz"] doubleValue],y=[b[@"hz"] doubleValue];
 return x==y||(x>0&&y>0&&fabs(x-y)<0.02);
}
static BOOL sameTarget(NSDictionary *saved,NSData *edid,NSDictionary *mode){
 return [saved[@"edid"] isEqual:edid]&&sameMode(saved[@"mode"],mode);
}
static NSString *modeTitle(NSDictionary *m){
 double hz=[m[@"hz"] doubleValue];
 return fmt(@"%@ × %@ · %@%@",m[@"width"],m[@"height"],hz?fmt(@"%.3f Hz",hz):@"Auto",
   [m[@"pixelsWide"] intValue]>[m[@"width"] intValue]?@" · HiDPI":@"");
}
static BOOL validRule(NSString *identifier,NSDictionary *rule){
 return [rule isKindOfClass:NSDictionary.class]&&[identifier isKindOfClass:NSString.class]&&
  [identifier isEqual:identity(rule[@"edid"])]&&[rule[@"name"] isKindOfClass:NSString.class]&&validMode(rule[@"mode"]);
}
static NSDictionary *rules(void){
 NSDictionary *raw=[NSDictionary dictionaryWithContentsOfFile:profilePath()];
 NSMutableDictionary *result=[NSMutableDictionary dictionary];
 for(NSString *k in raw)if(validRule(k,raw[k]))result[k]=raw[k];
 return result;
}
static BOOL storeRule(NSString *identifier,NSDictionary *rule){
 if(!identifier||(rule&&!validRule(identifier,rule)))return NO;
 NSString *path=profilePath();
 NSFileManager *fm=NSFileManager.defaultManager;
 if(![fm createDirectoryAtPath:path.stringByDeletingLastPathComponent withIntermediateDirectories:YES
                     attributes:@{NSFilePosixPermissions:@0700} error:nil])return NO;
 NSMutableDictionary *all=[NSMutableDictionary dictionaryWithContentsOfFile:path];
 if(!all&&[fm fileExistsAtPath:path])return NO;
 if(!all)all=[NSMutableDictionary dictionary];
 if(rule)all[identifier]=rule;else [all removeObjectForKey:identifier];
 return [all writeToFile:path atomically:YES];
}
static NSString *ruleKey(Display d){
 NSDictionary *all=rules();
 if(all[key(d)])return key(d);
 if(!CGDisplaySerialNumber(d)){
  for(NSString *k in all)if(matches(all[k][@"edid"],d)&&device(d,all[k][@"edid"]))return k;
 }
 return nil;
}
