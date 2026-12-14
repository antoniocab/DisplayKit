#define DISPLAYKIT_TESTS 1
#import "../Sources/Hardware.h"
#import "../Sources/Profiles.h"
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
static int fakeSet(Display d,id mode){
 activeModes[@(d)]=mode;changes++;return 0;
}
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
#define CGDisplaySetDisplayMode(d,m,c) fakeSet(d,m)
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
 assert(sameMode(high,mode(2560,1440,1,143.993)));
 assert(!sameMode(scaled,mode(1920,1080,2,60)));
 assert(!sameMode(normal,mode(1920,1080,2,60)));
 assert(!sameMode(normal,mode(1920,1080,1,0)));
 assert(!sameMode(normal,mode(1280,720,1,60)));
 assert(!validMode(@{}));assert(!validMode(mode(100,50,1,NAN)));
 assert(!validRule(identity(x),attempt(y,normal).rule));
 assert(validRule(identity(x),attempt(x,high).rule));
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
 [connected removeAllObjects];assert(findDisplay(x)==0);
 NSDictionary *job=jobDefinition(@"/test");
 assert([job[@"RunAtLoad"] boolValue]&&!job[@"KeepAlive"]);
 assert([[job[@"ProgramArguments"] lastObject] isEqual:@"--trigger"]);
 assert([job[@"LaunchEvents"][@"com.apple.iokit.matching"][@"displaykit.external"][@"IOPropertyMatch"][@"Location"] isEqual:@"External"]);
 puts("Profile and trigger tests passed");
}return 0;}
