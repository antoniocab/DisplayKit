#define DISPLAYKIT_TESTS 1
#import "../Sources/Hardware.h"
#import "../Sources/Profiles.h"
#import "../Sources/ModePicker.h"
#include <assert.h>

// Substitute display I/O only. Run the actual state machine without changing the desktop.
static NSMutableDictionary *connected,*activeModes,*desired,*reported;
static int writes,changes;
static BOOL mirrored;
static NSArray *fakeDevice(Display d,NSData *p){
 return d&&[connected[@(d)] isEqual:p]?@[@(d),reported[@(d)]]:nil;
}
static int fakeOverride(CFTypeRef av,int on,CFDataRef data){
 NSNumber *n=(__bridge NSNumber *)av;
 reported[n]=on?(__bridge NSData *)data:NSData.data;
 writes+=on?1:-1;return 0;
}
static Display stagedDisplay;
static id stagedMode;
static int cancelled,failNext;
static CGError fakeBegin(CGDisplayConfigRef *config){
 *config=(CGDisplayConfigRef)&stagedDisplay;return kCGErrorSuccess;
}
static CGError fakeConfigure(CGDisplayConfigRef config,Display d,id mode){
 if(failNext){failNext--;return kCGErrorFailure;}
 stagedDisplay=d;stagedMode=mode;return kCGErrorSuccess;
}
static CGError fakeComplete(CGDisplayConfigRef config,CGConfigureOption scope){
 assert(scope==kCGConfigureForSession);
 activeModes[@(stagedDisplay)]=stagedMode;changes++;return kCGErrorSuccess;
}
#define CGBeginDisplayConfiguration fakeBegin
#define CGConfigureDisplayWithDisplayMode(c,d,m,opts) fakeConfigure(c,d,m)
#define CGCompleteDisplayConfiguration fakeComplete
#define CGCancelDisplayConfiguration(c) (++cancelled)
#undef MODE
#define MODE(m) (m)
#define screens() connected.allKeys
#define matches(p,d) [connected[@(d)] isEqual:(p)]
#define device(d,p) fakeDevice(d,p)
#define current(d) activeModes[@(d)]
#define modes(d) desired[@(d)]
#define modeInfo(m) (m)
#define label(m) modeTitle(m)
#define CGDisplayIsInMirrorSet(d) mirrored
#define IOAVServiceSetVirtualEDIDMode fakeOverride
#define CGDisplaySetDisplayMode(d,m,c) abort()
static NSMutableArray<NSArray<NSString *> *> *launchctlCalls;
static NSMutableSet<NSString *> *loadedJobs;
static int fakeBootoutStatus;
static int fakeLaunchctl(NSArray<NSString *> *arguments,BOOL quiet){
 [launchctlCalls addObject:arguments];
 NSString *cmd=arguments.firstObject;
 if([cmd isEqual:@"print"]){
  NSString *label=[arguments[1] lastPathComponent];
  return [loadedJobs containsObject:label]?0:113;
 }
 if([cmd isEqual:@"bootstrap"]){
  NSString *label=[[arguments[2] lastPathComponent] stringByDeletingPathExtension];
  [loadedJobs addObject:label];
  return 0;
 }
 if([cmd isEqual:@"bootout"]){
  NSString *label=[arguments[1] lastPathComponent];
  if([loadedJobs containsObject:label]){
   [loadedJobs removeObject:label];
   return 0;
  }
  return fakeBootoutStatus;
 }
 return 0;
}
#define runLaunchctl fakeLaunchctl
#import "../Sources/Auto.h"

static NSData *sample(unsigned char serial){
 unsigned char bytes[128]={0,255,255,255,255,255,255,0,1,2,3,4,serial};
 for(int i=0;i<127;i++)bytes[127]-=bytes[i];
 return [NSData dataWithBytes:bytes length:128];
}
static NSDictionary *mode(int width,int height,int scale,double hz){
 return @{@"width":@(width),@"height":@(height),@"pixelsWide":@(width*scale),
          @"pixelsHigh":@(height*scale),@"hz":@(hz)};
}
static Attempt *attempt(NSData *p,NSDictionary *target){
 Attempt *a=[Attempt new];a.identifier=identity(p);
 a.rule=@{@"edid":p,@"name":@"Example",@"mode":target};
 return a;
}
int main(void){@autoreleasepool{
 NSData *x=sample(1),*y=sample(2);
 NSDictionary *normal=mode(1920,1080,1,60),*high=mode(2560,1440,1,144),*scaled=mode(1920,1080,2,59.94);
 NSArray *sampleModes=@[high,normal,scaled,mode(1920,1080,2,60),normal,mode(2560,1440,1,60),@{}];
 assert([rateText(143.993) isEqual:@"144 Hz"]&&[rateText(0) isEqual:@"Auto"]);
 assert([rateText(59.94) isEqual:@"59.94 Hz"]);
 NSArray *rates=choices(sampleModes,scaled,YES,YES);
 assert(rates.count==2&&[rates.lastObject isEqual:scaled]);
 NSArray *sizes=choices(sampleModes,high,NO,NO);
 assert(sizes.count==2&&[sizes.firstObject isEqual:high]);
 assert([densityTarget(sizes,scaled) isEqual:normal]);
 assert(!densityTarget(@[],normal));
 assert(sameMode(high,mode(2560,1440,1,143.993)));
 assert(!sameMode(scaled,mode(1920,1080,2,60)));
 assert(!sameMode(normal,mode(1920,1080,2,60)));
 assert(!sameMode(normal,mode(1920,1080,1,0)));
 assert(!sameMode(normal,mode(1280,720,1,60)));
 assert(!validMode(@{}));assert(!validMode(mode(100,50,1,NAN)));
 assert(!validRule(identity(x),attempt(y,normal).rule));
 assert(validRule(identity(x),attempt(x,high).rule));
 NSDictionary *saved=attempt(x,high).rule;
 assert(sameTarget(saved,x,mode(2560,1440,1,143.993)));
 assert(!sameTarget(saved,x,mode(2560,1440,2,144)));
 assert(!sameTarget(saved,x,mode(2560,1440,1,120)));
 assert(!sameTarget(saved,x,mode(2400,1350,2,144)));
 assert(!sameTarget(saved,y,high)&&!sameTarget(nil,x,high));
 assert(!validRule(identity(x),@{@"edid":@"bad"}));
 assert(!storeRule(identity(x),attempt(y,normal).rule));
 assert(storeRule(identity(x),attempt(x,normal).rule));
 assert(storeRule(identity(y),attempt(y,scaled).rule));
 assert(rules().count==2);
 assert(storeRule(identity(x),attempt(x,high).rule));
 assert([rules()[identity(x)][@"mode"] isEqual:high]);
 assert(storeRule(identity(x),nil)&&rules().count==1);
 assert([rules()[identity(y)][@"edid"] isEqual:y]);
 assert(storeRule(identity(y),nil)&&rules().count==0);
 connected=[@{@1:x,@2:y} mutableCopy];activeModes=[@{@1:normal,@2:normal} mutableCopy];
 desired=[@{@1:@[normal,high],@2:@[normal,scaled]} mutableCopy];
 reported=[@{@1:NSData.data,@2:y} mutableCopy];
 Attempt *a=attempt(x,high),*b=attempt(y,scaled);
 for(int i=0;i<18;i++){[a tick:i];[b tick:i];}
 assert(a.done&&b.done&&!a.failed&&!b.failed&&changes==2&&writes==1);
 assert([activeModes[@1] isEqual:high]&&[activeModes[@2] isEqual:scaled]);
 [attempt(x,high) tick:0];assert(changes==2&&writes==1);
 connected[@3]=x;assert(findDisplay(x)==0);
 [connected removeObjectForKey:@3];mirrored=YES;
 Attempt *skip=attempt(x,normal);[skip tick:0];assert(skip.done&&changes==2);
 mirrored=NO;reported[@1]=NSData.data;
 Attempt *bad=attempt(x,scaled);
 for(int i=0;i<18;i++)[bad tick:i];
 [bad timeout];assert(bad.failed&&writes==1&&changes==2);
 // Same point size and frequency must not be mistaken for a 2x framebuffer.
 NSDictionary *target=mode(2400,1350,2,144),*lo=mode(2400,1350,1,144);
 reported[@1]=x;activeModes[@1]=high;
 desired[@1]=@[high,lo,mode(2400,1350,2,120),target];
 changes=0;writes=0;
 Attempt *late=attempt(x,target);
 for(int i=0;i<stableSamples;i++)[late tick:i];
 assert(!late.done&&changes==1&&[activeModes[@1] isEqual:target]);
 activeModes[@1]=lo;
 [late tick:stableSamples];
 assert(!late.done&&changes==2&&[late.oldMode isEqual:high]);
 for(int i=stableSamples+1;i<=2*stableSamples;i++)[late tick:i];
 assert(late.done&&!late.failed&&[activeModes[@1] isEqual:target]&&writes==0);
 Attempt *ready=attempt(x,target);
 [ready tick:0];assert(!ready.done);
 [connected removeObjectForKey:@1];[ready tick:1];connected[@1]=x;
 for(int i=2;i<stableSamples+1;i++)[ready tick:i];
 assert(!ready.done);
 [ready tick:stableSamples+1];assert(ready.done&&changes==2&&writes==0);
 // A failed configuration is cancelled. A late mode may still be retried.
 activeModes[@1]=high;failNext=1;changes=0;
 Attempt *retry=attempt(x,target);
 for(int i=0;i<negotiationSteps;i++)[retry tick:i];
 assert(retry.done&&!retry.failed&&changes==1&&cancelled==1);
 // Persistent renegotiation cannot spin forever or lose the original mode.
 changes=0;activeModes[@1]=high;
 Attempt *unstable=attempt(x,target);
 for(int i=0;i<negotiationSteps;i++){if(i)activeModes[@1]=lo;[unstable tick:i];}
 assert(!unstable.done&&changes==modeAttempts);
 [unstable timeout];
 assert(unstable.failed&&changes==modeAttempts+1&&[activeModes[@1] isEqual:high]&&writes==0);
 [connected removeAllObjects];assert(findDisplay(x)==0);
 NSDictionary *job=jobDefinition(@"/test");
 assert([jobLabel isEqual:@"local.antoniocab.DisplayKit.auto"]);
 assert([legacyJobLabel isEqual:@"local.lgoled.DisplayKit.auto"]);
 assert([job[@"Label"] isEqual:jobLabel]);
 assert([jobPath().lastPathComponent isEqual:@"local.antoniocab.DisplayKit.auto.plist"]);
 assert([legacyJobPath().lastPathComponent isEqual:@"local.lgoled.DisplayKit.auto.plist"]);
 assert([job[@"RunAtLoad"] boolValue]&&!job[@"KeepAlive"]);
 assert([[job[@"ProgramArguments"] lastObject] isEqual:@"--trigger"]);
 assert([job[@"LaunchEvents"][@"com.apple.iokit.matching"][@"displaykit.external"][@"IOPropertyMatch"][@"Location"] isEqual:@"External"]);

 NSFileManager *fm=NSFileManager.defaultManager;
 launchctlCalls=[NSMutableArray array];loadedJobs=[NSMutableSet set];fakeBootoutStatus=3;
 assert([fm createDirectoryAtPath:launchAgentsDir() withIntermediateDirectories:YES attributes:nil error:nil]);
 NSDictionary *legacyPlist=@{@"Label":legacyJobLabel,@"ProgramArguments":@[@"/old/DisplayKit",@"--trigger"]};
 NSString *domain=fmt(@"gui/%u",getuid());
 NSString *legacyTarget=fmt(@"%@/%@",domain,legacyJobLabel);

 assert(storeRule(identity(x),attempt(x,high).rule));
 assert([legacyPlist writeToFile:legacyJobPath() atomically:YES]);
 [loadedJobs addObject:legacyJobLabel];
 assert(!configureJob(YES));
 assert(![fm fileExistsAtPath:legacyJobPath()]);
 assert(![loadedJobs containsObject:legacyJobLabel]);
 assert([launchctlCalls containsObject:(@[@"bootout",legacyTarget])]);
 assert(jobEnabled()&&jobLoaded());
 NSDictionary *registered=[NSDictionary dictionaryWithContentsOfFile:jobPath()];
 assert(![registered[@"EnvironmentVariables"][@"DISPLAYKIT_WORKER_ID"] isEqual:@"unknown"]);
 [launchctlCalls removeAllObjects];
 assert(!configureJob(YES));
 for(NSArray *call in launchctlCalls)assert([call.firstObject isEqual:@"print"]);
 NSMutableDictionary *oldJob=[registered mutableCopy];
 [oldJob removeObjectForKey:@"EnvironmentVariables"];
 assert([oldJob writeToFile:jobPath() atomically:YES]);
 assert(!configureJob(YES));
 assert([launchctlCalls containsObject:(@[@"bootout",fmt(@"%@/%@",domain,jobLabel)])]);
 assert([launchctlCalls containsObject:(@[@"bootstrap",domain,jobPath()])]);
 assert([[NSDictionary dictionaryWithContentsOfFile:jobPath()] isEqual:registered]);
 assert([[NSDictionary dictionaryWithContentsOfFile:jobPath()][@"Label"] isEqual:jobLabel]);

 [launchctlCalls removeAllObjects];
 assert([legacyPlist writeToFile:legacyJobPath() atomically:YES]);
 assert(!configureJob(NO));
 assert(![fm fileExistsAtPath:legacyJobPath()]&&![fm fileExistsAtPath:jobPath()]);
 assert(![loadedJobs containsObject:jobLabel]);
 assert([launchctlCalls containsObject:(@[@"bootout",legacyTarget])]);

 [launchctlCalls removeAllObjects];
 fakeBootoutStatus=113;
 assert([legacyPlist writeToFile:legacyJobPath() atomically:YES]);
 assert(!configureJob(NO));
 assert(![fm fileExistsAtPath:legacyJobPath()]);
 assert([launchctlCalls containsObject:(@[@"bootout",legacyTarget])]);

 [launchctlCalls removeAllObjects];
 assert(storeRule(identity(y),attempt(y,scaled).rule));
 assert([legacyPlist writeToFile:legacyJobPath() atomically:YES]);
 [loadedJobs addObject:legacyJobLabel];
 assert(storeRule(identity(x),nil)&&!disableUnusedJob());
 assert([fm fileExistsAtPath:legacyJobPath()]&&[loadedJobs containsObject:legacyJobLabel]);
 assert(storeRule(identity(y),nil)&&!disableUnusedJob());
 assert(![fm fileExistsAtPath:legacyJobPath()]&&![loadedJobs containsObject:legacyJobLabel]);

 assert(storeRule(identity(x),attempt(x,high).rule));
 assert(!configureJob(YES));
 assert([legacyPlist writeToFile:legacyJobPath() atomically:YES]);
 assert(storeRule(identity(x),nil)&&!disableUnusedJob());
 assert(![fm fileExistsAtPath:legacyJobPath()]&&![fm fileExistsAtPath:jobPath()]);
 assert(!jobEnabled()&&!jobLoaded());

 puts("Profile and trigger tests passed");
}return 0;}
