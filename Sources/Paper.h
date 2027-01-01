// Display-local effects. Never change ColorSync, accessibility, EDID or display modes.
static NSArray *paperNames(void){
 return @[L(@"Off"),L(@"Paper"),L(@"Color"),L(@"Sunset"),L(@"Amber"),L(@"Ember"),L(@"Red")];
}
#import "Cotton.h"
#import "PaperBackdrop.h"
static NSArray *paperControls(void){
 return @[L(@"Warmth"),L(@"Dimming"),L(@"Cotton texture"),L(@"Grayscale"),L(@"Matte paper")];
}
static const int paperMax[]={100,60,100,100,100};
static NSArray *paperDefaults(NSInteger index){
 // Warmth, dimming, cotton, grayscale and matte percentages.
 return @[@[@0,@0,@0,@0,@0],@[@7,@0,@55,@100,@25],@[@4,@0,@24,@0,@12],
          @[@32,@5,@36,@55,@20],@[@55,@8,@42,@100,@24],
          @[@80,@18,@38,@100,@28],@[@98,@25,@24,@100,@20]][index];
}
static NSColor *paperColor(NSInteger index){
 const unsigned int rgb[]={0xffffff,0xffe6b9,0xffdcaf,0xffae68,0xff930e,0xff491b,0xff1212};
 unsigned int c=rgb[index];
 return [NSColor colorWithSRGBRed:1 green:((c>>8)&255)/255. blue:(c&255)/255. alpha:1];
}
static NSArray *paperSchedule(void){
 return @[@[@480,@1],@[@1140,@3],@[@1290,@4],@[@1380,@5]];
}
static BOOL paperValidSchedule(NSArray *list){
 if(![list isKindOfClass:NSArray.class]||list.count!=4)return NO;
 NSInteger previous=-1;
 for(NSArray *row in list){
  if(![row isKindOfClass:NSArray.class]||row.count!=2||
     ![row[0] isKindOfClass:NSNumber.class]||![row[1] isKindOfClass:NSNumber.class])return NO;
  NSInteger t=[row[0] integerValue],p=[row[1] integerValue];
  if(t<=previous||t>=1440||p<0||p>6)return NO;
  previous=t;
 }
 return YES;
}
static NSInteger paperAt(NSArray *list,NSInteger minute){
 NSInteger result=[list.lastObject[1] integerValue];
 for(NSArray *row in list){
  if([row[0] integerValue]>minute)break;
  result=[row[1] integerValue];
 }
 return result;
}
static NSInteger paperIndex(NSDictionary *cfg,NSDate *now){
 if([cfg[@"scheduled"] boolValue]){
  NSDateComponents *c=[NSCalendar.currentCalendar components:NSCalendarUnitHour|NSCalendarUnitMinute fromDate:now];
  return paperAt(cfg[@"times"],c.hour*60+c.minute);
 }
 return [cfg[@"preset"] integerValue];
}
static NSArray *paperValues(NSDictionary *cfg,NSInteger index){
 NSArray *defaults=paperDefaults(index),*values=cfg[@(index).stringValue];
 if(!index||![values isKindOfClass:NSArray.class]||(values.count!=3&&values.count!=defaults.count))return defaults;
 NSMutableArray *out=[defaults mutableCopy];
 for(int i=0;i<values.count;i++){
  if(![values[i] isKindOfClass:NSNumber.class])return defaults;
  NSInteger v=[values[i] integerValue];
  if(i==2&&values.count==3)v=MIN(30,MAX(0,v))*100/30;
  out[i]=@(MAX(0,MIN(paperMax[i],v)));
 }
 return out;
}
static NSString *paperKey(NSString *identity){return [@"Paper.v1." stringByAppendingString:identity];}
static NSMutableDictionary *paperConfig(NSString *identity){
 NSMutableDictionary *cfg=[[prefs dictionaryForKey:paperKey(identity)] mutableCopy]?:[NSMutableDictionary dictionary];
 if(!paperValidSchedule(cfg[@"times"]))cfg[@"times"]=paperSchedule();
 if(![cfg[@"preset"] isKindOfClass:NSNumber.class]||[cfg[@"preset"] unsignedIntegerValue]>6)cfg[@"preset"]=@0;
 if(![cfg[@"scheduled"] isKindOfClass:NSNumber.class])cfg[@"scheduled"]=@NO;
 return cfg;
}
@interface DKPaperView:NSView
@property NSInteger preset;
@property(strong) CALayer *backdrop;
@property(copy) NSArray *values;
@end
@implementation DKPaperView
-(void)apply:(NSArray *)values{
 BOOL redraw=!self.backdrop||![self.values[2] isEqual:values[2]];
 self.values=values;
 [CATransaction begin];[CATransaction setDisableActions:YES];
 CALayer *next=paperBackdrop(self.window,self.superview,self.backdrop,values);
 if(!next)[self.backdrop removeFromSuperlayer];
 self.backdrop=next;
 if(redraw||!next)self.needsDisplay=YES;
 [CATransaction commit];
}
-(void)drawRect:(NSRect)dirty{
 CGFloat warmth=[self.values[0] doubleValue]/100.,dim=[self.values[1] doubleValue]/100.;
 CGFloat grain=[self.values[2] doubleValue]/100.;
 NSRectFillUsingOperation(dirty,NSCompositingOperationClear);
 if(!self.backdrop&&warmth){
  [[paperColor(self.preset) colorWithAlphaComponent:.56*warmth] setFill];NSRectFillUsingOperation(dirty,NSCompositingOperationSourceOver);
 }
 if(grain){
  CGFloat scale=self.window.backingScaleFactor?:1;
  CGContextRef ctx=NSGraphicsContext.currentContext.CGContext;
  CGContextSaveGState(ctx);CGContextSetAlpha(ctx,grain*.135);
  CGContextSetInterpolationQuality(ctx,kCGInterpolationNone);
  CGContextDrawTiledImage(ctx,CGRectMake(0,0,paperSide/scale,paperSide/scale),[paperTile() CGImageForProposedRect:NULL context:nil hints:nil]);
  CGContextRestoreGState(ctx);
 }
 if(self.backdrop)return;
 dim=1-(1-dim)*(1-.36*[self.values[4] doubleValue]/100.);
 [[NSColor.blackColor colorWithAlphaComponent:dim] setFill];NSRectFillUsingOperation(dirty,NSCompositingOperationSourceOver);
}
-(void)viewDidChangeBackingProperties{[super viewDidChangeBackingProperties];self.needsDisplay=YES;}
@end
static NSWindow *visualWindow(NSScreen *s){
 NSWindow *window=[[NSWindow alloc]initWithContentRect:s.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
 window.ignoresMouseEvents=YES;window.opaque=NO;window.hasShadow=NO;
 window.backgroundColor=NSColor.clearColor;window.level=NSStatusWindowLevel-1;
 window.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorIgnoresCycle;
 return window;
}
static BOOL paperAvailable(Display d){
 if(!CGDisplayIsActive(d)||CGDisplayIsInMirrorSet(d))return NO;
 for(NSNumber *n in screens())if(n.unsignedIntValue!=d&&[key(n.unsignedIntValue) isEqual:key(d)])return NO;
 return YES;
}
@interface DKPaper:NSObject
@property(strong) NSMutableDictionary<NSString *,NSWindow *> *windows;
@property(strong) NSTimer *timer;
@property BOOL paused;
@property EventHotKeyRef shortcut;
@property NSInteger registered;
@property(copy) Action changed;
@end
@implementation DKPaper
-(instancetype)init{
 if((self=[super init]))_windows=[NSMutableDictionary dictionary];
 return self;
}
-(void)dealloc{[self.timer invalidate];if(_shortcut)UnregisterEventHotKey(_shortcut);}
-(void)updateShortcut:(BOOL)active{
 NSInteger choice=[prefs integerForKey:@"PaperShortcut"];
 if(!active||choice<0||choice>2)choice=2;
 if(self.shortcut&&choice==self.registered)return;
 if(self.shortcut){UnregisterEventHotKey(self.shortcut);self.shortcut=NULL;}
 self.registered=choice;
 if(choice==2)return;
 EventHotKeyRef ref=NULL;
 if(!RegisterEventHotKey(choice?kVK_ANSI_P:kVK_Escape,controlKey|optionKey|cmdKey,
   (EventHotKeyID){'DKIT',4},GetApplicationEventTarget(),0,&ref))self.shortcut=ref;
}
-(void)reconcile{
 [self.timer invalidate];self.timer=nil;
 NSDate *now=NSDate.date,*next=nil;
 NSMutableSet *active=[NSMutableSet set];
 for(NSScreen *screen in NSScreen.screens){
  Display d=[screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
  NSString *identity=key(d);
  NSDictionary *cfg=paperConfig(identity);
  NSInteger preset=paperIndex(cfg,now);
  if(!preset&&![cfg[@"scheduled"] boolValue])continue;
  if(!paperAvailable(d))continue;
  if([cfg[@"scheduled"] boolValue])for(NSArray *row in cfg[@"times"]){
   NSInteger t=[row[0] integerValue];
   NSDate *date=[NSCalendar.currentCalendar nextDateAfterDate:now matchingHour:t/60 minute:t%60 second:0 options:NSCalendarMatchNextTime];
   if(date&&(!next||[date compare:next]==NSOrderedAscending))next=date;
  }
  if(!preset)continue;
  [active addObject:identity];
  NSWindow *window=self.windows[identity];
  if(!window){
   window=visualWindow(screen);
   DKPaperView *texture=[[DKPaperView alloc]initWithFrame:window.contentView.bounds];
   texture.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
   texture.wantsLayer=YES;
   [window.contentView addSubview:texture];
   self.windows[identity]=window;
  }
  [window setFrame:screen.frame display:NO];
  DKPaperView *view=(DKPaperView *)window.contentView.subviews.firstObject;
  view.preset=preset;[view apply:paperValues(cfg,preset)];
  if(self.paused)[window orderOut:nil];else if(!window.visible)[window orderFrontRegardless];
 }
 for(NSString *identity in self.windows.allKeys)if(![active containsObject:identity]){
  [self.windows[identity] orderOut:nil];[self.windows removeObjectForKey:identity];
 }
 if(!active.count)self.paused=NO;
 [self updateShortcut:active.count>0];
 if(next){
  __weak DKPaper *weak=self;
  self.timer=[[NSTimer alloc]initWithFireDate:next interval:0 repeats:NO block:^(NSTimer *timer){
   [weak refresh:nil];
  }];
  [NSRunLoop.mainRunLoop addTimer:self.timer forMode:NSRunLoopCommonModes];
 }
}
-(void)refresh:(NSNotification *)notification{
 [self reconcile];if(self.changed)self.changed();
}
-(void)toggle{
 if(!self.windows.count)return;
 self.paused=!self.paused;[self refresh:nil];
}
@end
