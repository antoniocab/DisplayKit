#import <xpc/xpc.h>
#import <CommonCrypto/CommonDigest.h>

#import "Profiles.h"

static NSString *const jobLabel=@"local.antoniocab.DisplayKit.auto";
static NSString *const legacyJobLabel=@"local.lgoled.DisplayKit.auto";
static NSString *launchAgentsDir(void){
#ifdef DISPLAYKIT_TESTS
 return [NSProcessInfo.processInfo.arguments[1] stringByAppendingPathComponent:@"LaunchAgents"];
#else
 return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/LaunchAgents"];
#endif
}
static NSString *jobPathForLabel(NSString *label){
 return [launchAgentsDir() stringByAppendingPathComponent:[label stringByAppendingPathExtension:@"plist"]];
}
static NSString *jobPath(void){return jobPathForLabel(jobLabel);}
static NSString *legacyJobPath(void){return jobPathForLabel(legacyJobLabel);}
static BOOL plistMatchesLabel(NSString *path,NSString *label){
 return [[[NSDictionary dictionaryWithContentsOfFile:path] objectForKey:@"Label"] isEqual:label];
}
static BOOL jobEnabled(void){return plistMatchesLabel(jobPath(),jobLabel);}
static BOOL legacyJobEnabled(void){return plistMatchesLabel(legacyJobPath(),legacyJobLabel);}
// An ad hoc rebuild can change the code signature without changing the path.
// Include the binary identity in the existing definition comparison so launchd
// renews the registration once, when the updated menu app opens.
static NSString *workerIdentity(NSString *exe){
 NSData *bytes=[NSData dataWithContentsOfFile:exe options:NSDataReadingMappedIfSafe error:nil];
 if(!bytes.length||bytes.length>UINT32_MAX)return @"unknown";
 unsigned char digest[CC_SHA256_DIGEST_LENGTH];
 CC_SHA256(bytes.bytes,(CC_LONG)bytes.length,digest);
 return [[NSData dataWithBytes:digest length:sizeof(digest)] base64EncodedStringWithOptions:0];
}
static NSDictionary *jobDefinition(NSString *exe){
 NSDictionary *match=@{@"IOProviderClass":@"DCPAVServiceProxy",
   @"IOPropertyMatch":@{@"Location":@"External"},@"IOMatchLaunchStream":@YES};
 return @{@"Label":jobLabel,@"ProgramArguments":@[exe,@"--trigger"],
   @"EnvironmentVariables":@{@"DISPLAYKIT_WORKER_ID":workerIdentity(exe)},
   @"RunAtLoad":@YES,@"LimitLoadToSessionType":@"Aqua",@"ThrottleInterval":@5,
   @"LaunchEvents":@{@"com.apple.iokit.matching":@{@"displaykit.external":match}}};
}
#ifndef runLaunchctl
static int runLaunchctl(NSArray<NSString *> *arguments,BOOL quiet){
 NSTask *task=[NSTask new];
 task.executableURL=[NSURL fileURLWithPath:@"/bin/launchctl"];
 task.arguments=arguments;
 if(quiet){
  task.standardOutput=NSFileHandle.fileHandleWithNullDevice;
  task.standardError=NSFileHandle.fileHandleWithNullDevice;
 }
 NSError *err=nil;
 if(![task launchAndReturnError:&err])return -1;
 [task waitUntilExit];return task.terminationStatus;
}
#endif
static int bootoutLabel(NSString *label,BOOL quiet){
 return runLaunchctl(@[@"bootout",fmt(@"gui/%u/%@",getuid(),label)],quiet);
}
static int launchJob(BOOL enable){
 NSString *domain=fmt(@"gui/%u",getuid());
 return enable?runLaunchctl(@[@"bootstrap",domain,jobPath()],NO):bootoutLabel(jobLabel,NO);
}
static BOOL jobLoadedForLabel(NSString *label){
 return runLaunchctl(@[@"print",fmt(@"gui/%u/%@",getuid(),label)],YES)==0;
}
static BOOL jobLoaded(void){return jobLoadedForLabel(jobLabel);}
static BOOL legacyJobPresent(void){
 return [NSFileManager.defaultManager attributesOfItemAtPath:legacyJobPath() error:nil]!=nil||jobLoadedForLabel(legacyJobLabel);
}
static NSString *cleanupLegacyJob(void){
 NSFileManager *fm=NSFileManager.defaultManager;
 NSString *path=legacyJobPath();
 BOOL exists=[fm attributesOfItemAtPath:path error:nil]!=nil;
 if(!exists&&!jobLoadedForLabel(legacyJobLabel))return nil;
 // Unload the legacy LaunchAgent before deleting its plist; ignore errors if not loaded.
 bootoutLabel(legacyJobLabel,YES);
 if(exists){
  NSError *err=nil;
  if(![fm removeItemAtPath:path error:&err])return err.localizedDescription;
 }
 return nil;
}
static NSString *configureJob(BOOL enable){
 NSFileManager *fm=NSFileManager.defaultManager;
 NSString *path=jobPath();
 if([fm fileExistsAtPath:path]&&!jobEnabled())return L(@"The registration file belongs to another service.");
 if(!enable){
  NSString *legacyError=cleanupLegacyJob();
  if(!jobEnabled())return legacyError;
  NSError *err=nil;
  if(![fm removeItemAtPath:path error:&err])return err.localizedDescription;
  int rc=launchJob(NO);
  if(rc&&rc!=3&&rc!=113)return fmt(L(@"Registration removed. Log out to finish unloading the service (%d)."),rc);
  return legacyError;
 }
 if(!rules().count)return L(@"Save a display mode and its EDID first.");
 NSString *legacyError=cleanupLegacyJob();
 if(legacyError)return legacyError;
 if(jobEnabled()&&jobLoaded()){
  if([jobDefinition(NSBundle.mainBundle.executablePath) isEqual:[NSDictionary dictionaryWithContentsOfFile:path]])return nil;
  if(launchJob(NO))return L(@"Could not update the trigger path.");
 }
 if(![fm fileExistsAtPath:path.stringByDeletingLastPathComponent]&&
    ![fm createDirectoryAtPath:path.stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil])
  return L(@"Could not create the LaunchAgents folder.");
 NSDictionary *job=jobDefinition(NSBundle.mainBundle.executablePath);
 if(![job isEqual:[NSDictionary dictionaryWithContentsOfFile:path]]&&![job writeToFile:path atomically:NO])return L(@"Could not save the trigger.");
 int rc=launchJob(YES);
 if(!jobLoaded())return fmt(L(@"Registration saved for your next login. macOS could not load it now (%d)."),rc);
 return nil;
}
static NSString *disableUnusedJob(void){
 if(rules().count||(!jobEnabled()&&!legacyJobPresent()))return nil;
 return configureJob(NO);
}
static Display findDisplay(NSData *p){
 Display found=0;
 for(NSNumber *n in screens()){
  Display d=n.unsignedIntValue;
  if(!matches(p,d))continue;
  if(found)return 0;
  found=d;
 }
 return found;
}
// Keep status keys so a previous run can be read in the newly selected language.
static NSString *triggerSummary(NSArray *entries){
 NSMutableArray *messages=[NSMutableArray array];
 for(NSDictionary *entry in entries){
  NSString *text=entry[@"mode"]?:L(entry[@"reason"]?:@"");
  if(entry[@"error"])text=fmt(L(@"EDID error 0x%x"),[entry[@"error"] unsignedIntValue]);
  [messages addObject:entry[@"name"]?fmt(@"%@ · %@",entry[@"name"],text):text];
 }
 return [messages componentsJoinedByString:@"  /  "];
}
static void reportJob(NSArray *entries){
 NSString *message=triggerSummary(entries);
 [prefs setObject:entries forKey:@"lastTriggerEntries"];
 fprintf(stderr,"%s\n",message.UTF8String);
 [prefs setObject:message forKey:@"lastTrigger"];
 [prefs setObject:NSDate.date forKey:@"lastTriggerDate"];
 [prefs synchronize];
}
// CGDisplaySetDisplayMode is scoped to the calling process. A launchd worker
// must commit to the current login session before it can exit.
static CGError setSessionMode(Display d,id mode){
 CGDisplayConfigRef config=NULL;
 CGError error=CGBeginDisplayConfiguration(&config);
 if(error)return error;
 error=CGConfigureDisplayWithDisplayMode(config,d,MODE(mode),NULL);
 if(error){CGCancelDisplayConfiguration(config);return error;}
 return CGCompleteDisplayConfiguration(config,kCGConfigureForSession);
}

// Five consecutive samples at 750 ms cover three seconds of stable output.
// Reserve verification time for the final retry and never extend the worker.
enum { negotiationSteps=18, stableSamples=5, modeAttempts=3 };
// Each rule progresses independently during one bounded negotiation window.
@interface Attempt:NSObject
@property(copy) NSString *identifier;
@property(strong) NSDictionary *rule;
@property(strong) id oldMode;
@property BOOL wrote,changed,seen,done,failed;
@property int settle,stable,attempts;
@property Display lastDisplay;
@property(copy) NSDictionary *status;
@end
@implementation Attempt
-(void)finish:(NSDictionary *)status failed:(BOOL)failed{
 NSMutableDictionary *entry=[status mutableCopy];
 entry[@"name"]=self.rule[@"name"];self.status=entry;
 self.done=YES;self.failed=failed;
}
-(void)tick:(int)step{
 if(self.done)return;
 NSData *data=self.rule[@"edid"];
 NSDictionary *requested=self.rule[@"mode"];
 Display d=findDisplay(data);
 if(d!=self.lastDisplay){self.stable=0;self.lastDisplay=d;}
 if(!d)return;
 self.seen=YES;
 if(CGDisplayIsInMirrorSet(d)){[self finish:@{@"reason":@"Mirrored · skipped"} failed:NO];return;}
 if(step<self.settle)return;
 NSArray *dev=device(d,data);
 id active=current(d);
 if(!dev||!active){self.stable=0;return;}
 if(![data isEqual:dev[1]]){
  self.stable=0;
  if(self.wrote||self.changed||step+3+stableSamples>=negotiationSteps)return;
  IOReturn result=IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)dev[0],1,(__bridge CFDataRef)data);
  if(result){[self finish:@{@"error":@(result)} failed:YES];return;}
  self.wrote=YES;self.settle=step+3;return;
 }
 if(sameMode(requested,modeInfo(active))){
  self.stable++;
  if(self.stable>=stableSamples)[self finish:@{@"mode":label(active)} failed:NO];
  return;
 }
 self.stable=0;
 if(self.attempts>=modeAttempts||step+stableSamples>=negotiationSteps)return;
 id best=nil;double distance=INFINITY;
 for(id m in modes(d)){
  NSDictionary *candidate=modeInfo(m);
  if(!sameMode(requested,candidate))continue;
  double delta=fabs([requested[@"hz"] doubleValue]-[candidate[@"hz"] doubleValue]);
  if(delta<distance){best=m;distance=delta;}
 }
 if(best){
  self.attempts++;
  if(!setSessionMode(d,best)){
   if(!self.changed)self.oldMode=active;
   self.changed=YES;
  }
  self.settle=step+1;
 }
}
-(void)timeout{
 if(self.done)return;
 if(!self.seen){[self finish:@{@"reason":@"Disconnected or ambiguous"} failed:NO];return;}
 NSData *data=self.rule[@"edid"];
 Display d=findDisplay(data);
 NSArray *dev=device(d,data);
 if(dev&&!CGDisplayIsInMirrorSet(d)){
  if(self.changed&&self.oldMode){
   // A reconnect may have invalidated the previous CoreGraphics mode object.
   for(id m in modes(d))if(sameMode(modeInfo(m),modeInfo(self.oldMode))){
    setSessionMode(d,m);break;
   }
  }
  if(self.wrote)IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)dev[0],0,NULL);
 }
 [self finish:@{@"reason":@"Mode not confirmed · check the connection"} failed:YES];
}
@end
static int applyProfiles(BOOL background){
 NSDictionary *all=rules();
 if(!all.count){reportJob(@[@{@"reason":@"No profiles configured"}]);return 0;}
 NSMutableArray<Attempt *> *attempts=[NSMutableArray array];
 for(NSString *k in all){
  Attempt *a=[Attempt new];a.identifier=k;a.rule=all[k];[attempts addObject:a];
 }
 for(int step=0;step<negotiationSteps;step++){@autoreleasepool{
  [NSThread sleepForTimeInterval:step==0?1.5:.75];
  if(background&&!jobEnabled()&&!legacyJobEnabled())return 0;
  NSDictionary *latest=rules();
  BOOL pending=NO;
  for(Attempt *a in attempts){
   if(![latest[a.identifier] isEqual:a.rule]){[a finish:@{@"reason":@"Profile changed · skipped"} failed:NO];continue;}
   [a tick:step];
   if(!a.done&&(a.seen||step<5))pending=YES;
  }
  if(!pending)break;
 }}
 int result=0;
 NSMutableArray *messages=[NSMutableArray array];
 for(Attempt *a in attempts){
  [a timeout];if(a.failed)result=4;
  [messages addObject:a.status];
 }
 reportJob(messages);return result;
}
static int triggerMain(void){
 __block unsigned generation=0;
 xpc_set_event_stream_handler("com.apple.iokit.matching",dispatch_get_main_queue(),^(xpc_object_t e){
  generation++;
 });
 int result=0;
 for(int i=0;i<2;i++){
  [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.6]];
  unsigned before=generation;
  result=applyProfiles(YES);
  [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.6]];
  if(result||generation==before)break;
 }
 return result;
}
