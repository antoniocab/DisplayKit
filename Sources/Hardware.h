#import "Language.h"
#import <Cocoa/Cocoa.h>
#import <IOKit/IOKitLib.h>
#import <ServiceManagement/ServiceManagement.h>
#import <Carbon/Carbon.h>
extern CFTypeRef IOAVServiceCreateWithService(CFAllocatorRef,io_service_t);
extern IOReturn IOAVServiceCopyEDID(CFTypeRef,CFDataRef *);
extern IOReturn IOAVServiceSetVirtualEDIDMode(CFTypeRef,uint32_t,CFDataRef);
typedef CGDirectDisplayID Display;
#define prefs NSUserDefaults.standardUserDefaults
#define fmt(...) [NSString stringWithFormat:__VA_ARGS__]
static BOOL valid(NSData *data){
 const unsigned char *b=data.bytes;
 if(data.length<128 || data.length!=128*(1+b[126]) ||
 memcmp(b,"\0\xff\xff\xff\xff\xff\xff\0",8)) return NO;
 for(int i=0;i<data.length;i+=128){
  unsigned char sum=0;
  for(int j=0;j<128;j++) sum+=b[i+j];
  if(sum)return NO;
 }
 return YES;
}
static NSArray *screens(void){
 Display ids[64];uint32_t count=0;
 NSMutableArray *out=[NSMutableArray array];
 if(!CGGetOnlineDisplayList(64,ids,&count))
  for(unsigned i=0;i<count;i++)[out addObject:@(ids[i])];
 return out;
}
static NSString *key(Display d){
 return fmt(@"%04x-%04x-%08x",CGDisplayVendorNumber(d),CGDisplayModelNumber(d),CGDisplaySerialNumber(d));
}
static BOOL matches(NSData *data,Display d){
 if(!valid(data)||CGDisplayIsBuiltin(d))return NO;
 const unsigned char *b=data.bytes;
 uint32_t serial;memcpy(&serial,b+12,4);
 return (b[8]*256u+b[9])==CGDisplayVendorNumber(d)&&(b[11]*256u+b[10])==CGDisplayModelNumber(d)
 && (!CGDisplaySerialNumber(d)||CGDisplaySerialNumber(d)==serial);
}
static NSArray *device(Display d,NSData *profile){
 if(!d||CGDisplayIsBuiltin(d)||!CGDisplayIsOnline(d))return nil;
 io_iterator_t iter;
 if(IOServiceGetMatchingServices(0,IOServiceMatching("DCPAVServiceProxy"),&iter))return nil;
 io_service_t s;
 NSMutableArray *found=[NSMutableArray array];
 while((s=IOIteratorNext(iter))){
  NSString *location=CFBridgingRelease(IORegistryEntryCreateCFProperty(s,CFSTR("Location"),NULL,0));
  if([location isEqual:@"External"]){
   id av=CFBridgingRelease(IOAVServiceCreateWithService(NULL,s));
   CFDataRef raw=NULL;
   if(av && !IOAVServiceCopyEDID((__bridge CFTypeRef)av,&raw) && raw){
    NSData *data=CFBridgingRelease(raw);
    if(matches(data,d)&&(!profile||(valid(profile)&&!memcmp(data.bytes+8,profile.bytes+8,8))))
     [found addObject:@[av,data]];
   }
  }
  IOObjectRelease(s);
 }
 IOObjectRelease(iter);
 return found.count==1?found.firstObject:nil;
}
static NSArray *modes(Display d){
 return CFBridgingRelease(CGDisplayCopyAllDisplayModes(d,(__bridge CFDictionaryRef)@{(__bridge NSString*)kCGDisplayShowDuplicateLowResolutionModes:@YES}))?:@[];
}
#define MODE(o) ((__bridge CGDisplayModeRef)(o))
static BOOL retina(id obj){return CGDisplayModeGetPixelWidth(MODE(obj))>CGDisplayModeGetWidth(MODE(obj));}
static NSString *label(id obj){
 if(!obj)return L(@"No mode");
 CGDisplayModeRef m=MODE(obj);
 double hz=CGDisplayModeGetRefreshRate(m);
 return fmt(@"%zu × %zu  ·  %@%@",CGDisplayModeGetWidth(m),CGDisplayModeGetHeight(m),
 hz>0?fmt(@"%.3f Hz",hz):@"Auto",retina(obj)?@"  2×":@"");
}
static id current(Display d){return CFBridgingRelease(CGDisplayCopyDisplayMode(d));}
static void notice(NSString *msg){
 NSAlert *a=[NSAlert new];a.messageText=@"DisplayKit";a.informativeText=msg;
 [NSApp activateIgnoringOtherApps:YES];[a runModal];
}
static NSString *nameOf(Display d){
 for(NSScreen *s in NSScreen.screens)
  if([s.deviceDescription[@"NSScreenNumber"] unsignedIntValue]==d)return s.localizedName;
 return fmt(L(@"Display %u"),d);
}
static BOOL mirror(Display d,Display source){
 CGDisplayConfigRef conf;
 if(CGBeginDisplayConfiguration(&conf))return NO;
 if(CGConfigureDisplayMirrorOfDisplay(conf,d,source)){CGCancelDisplayConfiguration(conf);return NO;}
 return !CGCompleteDisplayConfiguration(conf,kCGConfigureForSession);
}
