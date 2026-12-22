#import "Scaling.h"

static NSString *scaleUnavailable(void){
 return L(@"The scaling file is unreadable, contains other settings or has changed outside DisplayKit. It was left untouched.");
}
static void applyScaling(unsigned v,unsigned p,NSDictionary *state,NSData *target,NSString *name){
 if(!target||[state[@"current"] isEqual:target])return;
 NSString *cmd=scaleCommand(v,p,state,target);
 if(!cmd||![scaleLoad(v,p) isEqual:state]){notice(scaleUnavailable());return;}
 NSAlert *prompt=[NSAlert new];
 prompt.messageText=fmt(L(@"Change scaling for %@?"),name);
 NSArray *current=scaleEntries(state[@"current"],v,p),*next=scaleEntries(target,v,p);
 NSMutableArray *changes=[NSMutableArray array];
 for(int adding=1;adding>=0;adding--){
  NSArray *list=adding?next:current;
  NSMutableArray *sizes=[NSMutableArray array];
  for(NSData *entry in list){
   if([(adding?current:next) containsObject:entry])continue;
   NSSize size=scaleSize(entry);
   [sizes addObject:fmt(@"%.0f × %.0f",size.width,size.height)];
  }
  if(sizes.count){
   NSString *description=sizes.count<=5?[sizes componentsJoinedByString:@", "]:fmt(L(@"%lu resolutions"),(unsigned long)sizes.count);
   [changes addObject:fmt(@"%@  %@",adding?@"+":@"−",description)];
  }
 }
 if(!target.length)[changes addObject:L(@"The scaling override will be removed.")];
 [changes addObject:fmt(L(@"All displays of this model (%@) are affected. EDID and automation stay unchanged. Reconnect after applying. Restore from Settings → Displays."),scaleID(v,p))];
 prompt.informativeText=[changes componentsJoinedByString:@"\n\n"];
 [prompt addButtonWithTitle:L(@"Cancel")];[prompt addButtonWithTitle:L(@"Apply Scaling")];
 [NSApp activateIgnoringOtherApps:YES];
 if([prompt runModal]!=NSAlertSecondButtonReturn)return;
 NSDictionary *error=nil;
 NSAppleScript *script=[[NSAppleScript alloc]initWithSource:scaleScript(cmd)];
 BOOL ok=[script executeAndReturnError:&error]!=nil;
 if(!ok&&[error[NSAppleScriptErrorNumber] integerValue]==-128)return;
 NSDictionary *result=scaleLoad(v,p);
 if(!ok||![result[@"current"] isEqual:target]||![result[@"original"] isEqual:state[@"original"]]){
  notice(L(@"Could not verify the scaling change. Check administrator access and reopen Advanced HiDPI before retrying."));return;
 }
 notice(L(@"Reconnect the display, then check HiDPI and the available refresh rates. Restart if needed. macOS may omit unsupported modes."));
}

static NSDictionary *scaleRates(Display d){
 NSMutableDictionary *result=[NSMutableDictionary dictionary];
 for(id obj in modes(d)){
  CGDisplayModeRef m=MODE(obj);
  size_t w=CGDisplayModeGetWidth(m),h=CGDisplayModeGetHeight(m);
  if(CGDisplayModeGetPixelWidth(m)!=2*w||CGDisplayModeGetPixelHeight(m)!=2*h)continue;
  NSData *entry=scaleEntry(w,h);if(!entry)continue;
  NSMutableSet *rates=result[entry];
  if(!rates){rates=[NSMutableSet set];result[entry]=rates;}
  [rates addObject:@(CGDisplayModeGetRefreshRate(m))];
 }
 NSMutableDictionary *labels=[NSMutableDictionary dictionary];
 for(NSData *entry in result){
  NSMutableOrderedSet *parts=[NSMutableOrderedSet orderedSet];
  for(NSNumber *hz in [[result[entry] allObjects] sortedArrayUsingSelector:@selector(compare:)])
   [parts addObject:rateText(hz.doubleValue)];
  labels[entry]=[parts.array componentsJoinedByString:@" · "];
 }
 return labels;
}

@interface DKScalingEditor:NSObject
@property unsigned vendor,product;
@property(strong) NSDictionary *snapshot,*rates;
@property(strong) NSMutableArray<NSData *> *rows;
@property(strong) NSMutableOrderedSet<NSData *> *selected;
@property(strong) NSScrollView *list;
@property(strong) NSTextField *width,*height,*feedback;
@property(strong) NSButton *apply;
@property(strong) NSData *restoring;
@end
@implementation DKScalingEditor
-(NSArray *)entries:(NSString *)field{
 return scaleEntries(self.snapshot[field],self.vendor,self.product);
}
-(void)refreshButton{
 self.apply.enabled=self.restoring!=nil||![self.selected.set isEqual:[NSSet setWithArray:[self entries:@"current"]]];
}
-(void)choose:(NSButton *)sender{
 self.restoring=nil;
 NSData *entry=self.rows[sender.tag];
 if(sender.state)[self.selected addObject:entry];else [self.selected removeObject:entry];
 self.feedback.stringValue=@"";[self refreshButton];
}
-(void)render{
 DKCanvas *canvas=[[DKCanvas alloc]initWithFrame:NSMakeRect(0,0,390,MAX(1,self.rows.count)*44)];
 self.list.documentView=canvas;
 NSInteger i=0;
 for(NSData *e in self.rows){
  NSSize size=scaleSize(e);CGFloat y=i*44;
  NSButton *box=[NSButton checkboxWithTitle:fmt(@"%.0f × %.0f",size.width,size.height) target:self action:@selector(choose:)];
  box.frame=NSMakeRect(6,y+1,158,22);box.tag=i++;box.state=[self.selected containsObject:e];
  [canvas addSubview:box];
  NSString *status=self.rates[e]?L(@"Available"):L(@"Not listed by macOS");
  NSTextField *badge=[NSTextField labelWithString:status];
  badge.textColor=self.rates[e]?NSColor.labelColor:NSColor.secondaryLabelColor;
  badge.alignment=NSTextAlignmentRight;badge.frame=NSMakeRect(166,y+4,210,19);[canvas addSubview:badge];
  NSString *pixels=fmt(@"%.0f × %.0f px",size.width*2,size.height*2);
  NSString *detail=self.rates[e]?fmt(@"%@  ·  %@",pixels,self.rates[e]):pixels;
  NSTextField *info=[NSTextField labelWithString:detail];info.font=[NSFont systemFontOfSize:11];
  info.textColor=NSColor.secondaryLabelColor;info.toolTip=detail;info.lineBreakMode=NSLineBreakByTruncatingTail;
  info.frame=NSMakeRect(26,y+23,350,18);[canvas addSubview:info];
  box.accessibilityHelp=fmt(@"%@ · %@",status,detail);
 }
 [self refreshButton];
}
-(void)addEntry:(id)sender{
 NSData *entry=scaleInput(self.width.stringValue,self.height.stringValue);
 if(!entry){self.feedback.stringValue=L(@"Enter whole numbers from 320 × 240 to 8192 × 8192.");return;}
 if([self.selected containsObject:entry]){self.feedback.stringValue=L(@"Already selected.");return;}
 if(self.selected.count>=64){self.feedback.stringValue=L(@"Select up to 64 resolutions.");return;}
 self.restoring=nil;
 if(![self.rows containsObject:entry])[self.rows addObject:entry];
 [self.selected addObject:entry];
 self.width.stringValue=@"";self.height.stringValue=@"";self.feedback.stringValue=@"";
 [self render];
 [self.list.documentView scrollRectToVisible:NSMakeRect(0,[self.rows indexOfObject:entry]*44,300,44)];
}
-(void)resetSelection:(NSButton *)sender{
 NSString *field=sender.tag?@"original":@"previous";
 NSArray *values=[self entries:field];
 self.restoring=self.snapshot[field];
 self.width.stringValue=@"";self.height.stringValue=@"";
 self.selected=[NSMutableOrderedSet orderedSetWithArray:values];
 for(NSData *e in values)if(![self.rows containsObject:e])[self.rows addObject:e];
 self.feedback.stringValue=L(@"Review the restored selection and click Apply Scaling.");
 [self render];
}
-(NSView *)contentFor:(Display)d{
 self.rates=scaleRates(d);
 self.rows=[[self entries:@"current"] mutableCopy];
 self.selected=[NSMutableOrderedSet orderedSetWithArray:self.rows];
 // Preserve the aspect ratio of the widest 1x mode, including ultrawide panels.
 NSUInteger w=0,h=0;
 for(id m in modes(d))if(!retina(m)&&CGDisplayModeGetWidth(MODE(m))>w){
  w=CGDisplayModeGetWidth(MODE(m));h=CGDisplayModeGetHeight(MODE(m));
 }
 if(w&&h){
  NSUInteger unit=w,b=h;
  while(b){NSUInteger remainder=unit%b;unit=b;b=remainder;}
  for(NSNumber *width in @[@(w*3/4),@(w*9/10),@(w*15/16),@(w-w/unit),@(w)]){
   NSInteger x=width.integerValue;
   NSData *entry=scaleEntry(x,lround(x*(double)h/w));
   if(entry&&![self.rows containsObject:entry])[self.rows addObject:entry];
  }
 }
 DKCanvas *view=[[DKCanvas alloc]initWithFrame:NSMakeRect(0,0,408,326)];
 self.list=[[NSScrollView alloc]initWithFrame:NSMakeRect(0,0,408,222)];
 self.list.hasVerticalScroller=YES;self.list.autohidesScrollers=YES;self.list.borderType=NSBezelBorder;
 [view addSubview:self.list];
 self.width=[NSTextField new];self.height=[NSTextField new];
 self.width.frame=NSMakeRect(2,234,116,24);self.height.frame=NSMakeRect(144,234,116,24);
 self.width.placeholderString=L(@"Width");self.height.placeholderString=L(@"Height");
 for(NSTextField *field in @[self.width,self.height]){
  field.accessibilityLabel=field.placeholderString;field.target=self;field.action=@selector(addEntry:);[view addSubview:field];
 }
 NSTextField *times=[NSTextField labelWithString:@"×"];times.frame=NSMakeRect(125,236,16,20);[view addSubview:times];
 NSButton *plus=[NSButton buttonWithTitle:L(@"Add") target:self action:@selector(addEntry:)];
 plus.frame=NSMakeRect(270,230,138,32);[view addSubview:plus];
 self.feedback=[NSTextField labelWithString:@""];self.feedback.font=[NSFont systemFontOfSize:12];
 self.feedback.frame=NSMakeRect(2,263,404,21);[view addSubview:self.feedback];
 for(int i=0;i<2;i++){
  NSButton *b=[NSButton buttonWithTitle:i?L(@"Restore Original"):L(@"Undo Last Change") target:self action:@selector(resetSelection:)];
  b.tag=i;b.frame=NSMakeRect(i*209,290,199,32);
  b.enabled=![self.snapshot[i?@"original":@"previous"] isEqual:self.snapshot[@"current"]];
  [view addSubview:b];
 }
 if(![self.snapshot[@"journal"] length]){
  self.feedback.textColor=NSColor.secondaryLabelColor;
  self.feedback.stringValue=L(@"The first change saves the original scaling configuration.");
 }
 [self render];return view;
}
-(void)edit:(Display)d{
 self.vendor=CGDisplayVendorNumber(d);self.product=CGDisplayModelNumber(d);
 if(!CGDisplayIsOnline(d)||CGDisplayIsBuiltin(d)||controller.virtuals[@(d)])return;
 self.snapshot=scaleLoad(self.vendor,self.product);
 if(!self.snapshot){notice(scaleUnavailable());return;}
 NSAlert *a=[NSAlert new];a.messageText=fmt(@"%@ · %@",L(@"Advanced HiDPI"),nameOf(d));
 a.informativeText=L(@"Check the logical sizes to request. Uncheck to remove. Rates reflect current macOS modes. Changes apply to all displays of this model.");
 self.apply=[a addButtonWithTitle:L(@"Apply Scaling")];[a addButtonWithTitle:L(@"Cancel")];
 a.accessoryView=[self contentFor:d];
 [NSApp activateIgnoringOtherApps:YES];
 while(YES){
  if([a runModal]!=NSAlertFirstButtonReturn)return;
  if(!self.width.stringValue.length&&!self.height.stringValue.length)break;
  [self addEntry:nil];
 }

 if(!CGDisplayIsOnline(d)||CGDisplayVendorNumber(d)!=self.vendor||CGDisplayModelNumber(d)!=self.product){
  notice(L(@"Display disconnected. Reopen Advanced HiDPI."));return;
 }
 NSData *target=self.restoring?:scaleEncode(self.selected.array,self.vendor,self.product);
 if(!target){notice(L(@"Select up to 64 resolutions."));return;}
 applyScaling(self.vendor,self.product,self.snapshot,target,nameOf(d));
}
@end

// Recovery must also work from another display with the affected cable unplugged.
static NSArray *scaleBackups(void){
 NSString *folder=[scaleRoot stringByAppendingPathComponent:@".DisplayKit"];
 NSMutableArray *out=[NSMutableArray array];
 for(NSString *file in [NSFileManager.defaultManager contentsOfDirectoryAtPath:folder error:nil]){
  unsigned v,p;
  if(sscanf(file.UTF8String,"%8x-%8x",&v,&p)!=2||![file isEqual:scaleJournal(v,p).lastPathComponent])continue;
  [out addObject:@[@(v),@(p)]];
 }
 return out;
}
