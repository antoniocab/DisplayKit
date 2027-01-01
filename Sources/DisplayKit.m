#import "Hardware.h"
#import "Auto.h"
#import "Virtual.h"
#import "Preview.h"
typedef void (^Action)(void);
#import "Paper.h"
@class DKPanel;
@interface Controller:NSObject<NSMenuDelegate>
@property(strong) NSStatusItem *item;
@property(strong) NSMutableDictionary *virtuals,*shades,*awake;
@property(strong) NSMutableSet *known;
@property(strong) Preview *preview;
@property(strong) DKPanel *panel;
@property(strong) DKPaper *paper;
@property(strong) NSMutableSet *edidErrors;
-(void)run:(NSMenuItem *)item;
-(void)saveTarget:(Display)d;
-(void)quitWithoutApplying;
-(void)mode:(id)mode display:(Display)d;
-(void)shade:(Display)d opacity:(double)alpha warm:(BOOL)warm;
@property BOOL pending;
@property unsigned serial;
@end
static Controller *controller;
static OSStatus hotkey(EventHandlerCallRef handler,EventRef event,void *context);
static NSMenuItem *button(NSMenu *menu,NSString *name,Action action){
 NSMenuItem *i=[menu addItemWithTitle:name action:action?@selector(run:):NULL keyEquivalent:@""];
 i.target=controller;i.representedObject=[action copy];return i;
}
static NSMenu *section(NSMenu *menu,NSString *name){
 NSMenu *sub=[[NSMenu alloc]initWithTitle:name];button(menu,name,nil).submenu=sub;return sub;
}
static void divider(NSMenu *m){[m addItem:NSMenuItem.separatorItem];}
static void toggle(NSMenu *m,NSString *title,NSString *k){
 button(m,title,^{[prefs setBool:![prefs boolForKey:k] forKey:k];}).state=[prefs boolForKey:k];
}
static NSString *ask(NSString *title,NSString *initial){
 NSAlert *a=[NSAlert new];a.messageText=title;
 NSTextField *f=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,320,26)];
 f.stringValue=initial;a.accessoryView=f;[a addButtonWithTitle:L(@"OK")];[a addButtonWithTitle:L(@"Cancel")];
 [NSApp activateIgnoringOtherApps:YES];a.window.initialFirstResponder=f;
 return [a runModal]==NSAlertFirstButtonReturn?f.stringValue:nil;
}
static NSData *profile(Display d){
 NSData *p=[prefs dataForKey:[@"edid." stringByAppendingString:key(d)]];
 NSString *k=ruleKey(d);
 if(!p&&k)p=rules()[k][@"edid"];
 return matches(p,d)?p:nil;
}
static NSString *edidAutoKey(Display d){return fmt(@"auto.%@",key(d));}
static NSString *tested(Display d){return fmt(@"tested.%@",key(d));}
static BOOL confirmedProfile(Display d,NSData *data,NSDictionary *saved){
 return data&&([data isEqual:[prefs dataForKey:tested(d)]]||[data isEqual:saved[@"edid"]]);
}
#import "Panel.h"
@implementation Controller
-(void)run:(NSMenuItem *)i{
 Action block=i.representedObject;
 if(block&&!self.pending)block();
}
-(BOOL)confirmVirtualQuit{
 NSAlert *alert=[NSAlert new];
 alert.messageText=L(@"Quit DisplayKit?");
 alert.informativeText=L(@"Virtual displays created by DisplayKit will disconnect. Windows may move to another display.");
 [alert addButtonWithTitle:L(@"Cancel")];
 [alert addButtonWithTitle:L(@"Quit DisplayKit")];
 [NSApp activateIgnoringOtherApps:YES];
 return [alert runModal]==NSAlertSecondButtonReturn;
}
-(BOOL)canQuit{
 if(self.pending||NSApp.modalWindow)return NO;
 return !self.virtuals.count||[self confirmVirtualQuit];
}
-(void)quitWithoutApplying{
 if(![self canQuit])return;
 [self.preview stop];
 [NSApp terminate:nil];
}
-(void)installQuitShortcut{
 // A local monitor also handles the status popover in this menu-bar-only app.
 [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent *(NSEvent *event){
  NSEventModifierFlags mods=event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagShift|NSEventModifierFlagControl);
  if(mods!=NSEventModifierFlagCommand||![event.charactersIgnoringModifiers.lowercaseString isEqual:@"q"])return event;
  if(!event.isARepeat)[self quitWithoutApplying];
  return nil;
 }];
}
-(void)start{
 [self installQuitShortcut];
 self.virtuals=[NSMutableDictionary dictionary];self.shades=[NSMutableDictionary dictionary];
 self.awake=[NSMutableDictionary dictionary];self.known=[NSMutableSet set];
 self.item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
 self.item.button.image=[NSImage imageWithSystemSymbolName:@"display" accessibilityDescription:@"DisplayKit"];
 self.item.button.imagePosition=NSImageOnly;
 self.edidErrors=[NSMutableSet set];
 self.panel=[DKPanel new];
 self.item.button.target=self.panel;self.item.button.action=@selector(toggle:);
 [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(refresh:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
 for(NSString *n in @[NSWorkspaceDidWakeNotification,NSWorkspaceScreensDidWakeNotification])
  [NSWorkspace.sharedWorkspace.notificationCenter addObserver:self selector:@selector(wake:) name:n object:nil];
 InstallApplicationEventHandler(hotkey,1,((EventTypeSpec[]){{kEventClassKeyboard,kEventHotKeyPressed}}),NULL,NULL);
 [self registerKeys];
 self.paper=[DKPaper new];
 __weak Controller *weak=self;
 self.paper.changed=^{
  for(NSWindow *w in weak.shades.allValues){
   if(weak.paper.paused)[w orderOut:nil];else if(!w.visible)[w orderFrontRegardless];
  }
  weak.item.button.image=[NSImage imageWithSystemSymbolName:weak.paper.paused?@"pause.circle":@"display" accessibilityDescription:@"DisplayKit"];
  if(weak.panel.popover.shown)[weak.panel reload];
 };
 for(NSString *name in @[NSSystemClockDidChangeNotification,NSSystemTimeZoneDidChangeNotification])
  [NSNotificationCenter.defaultCenter addObserver:self.paper selector:@selector(refresh:) name:name object:nil];
 [self.paper reconcile];
 if((jobEnabled()||legacyJobEnabled())&&rules().count){
  NSString *error=configureJob(YES);
  if(error)notice(error);
 }else if(!rules().count&&[NSFileManager.defaultManager attributesOfItemAtPath:legacyJobPath() error:nil]!=nil){
  NSString *error=cleanupLegacyJob();
  if(error)notice(error);
 }
 [self refresh:nil];
}
-(void)registerKeys{
 static EventHotKeyRef refs[3];
 int keys[]={kVK_ANSI_1,kVK_ANSI_2,kVK_ANSI_3};
 for(int i=0;i<3;i++){
  if(refs[i]){UnregisterEventHotKey(refs[i]);refs[i]=NULL;}
  if([prefs boolForKey:@"keys"]&&RegisterEventHotKey(keys[i],controlKey|optionKey|cmdKey,(EventHotKeyID){'DKIT',i+1},GetApplicationEventTarget(),0,&refs[i]))
   notice(fmt(L(@"Could not register shortcut %d."),i+1));
 }
}
-(void)wake:(NSNotification *)n{[self.known removeAllObjects];[self refresh:nil];}
-(void)refresh:(NSNotification *)n{
 // Remove displaced overlays before macOS can leave them on a remaining display.
 if(n)[self.paper reconcile];
 [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(sync) object:nil];
 [self performSelector:@selector(sync) withObject:nil afterDelay:2];
}
-(void)sync{
 if(self.pending){[self refresh:nil];return;}
 NSMutableSet *connected=[NSMutableSet set];
 for(NSNumber *num in screens()){
  Display d=num.unsignedIntValue;NSString *k=key(d);[connected addObject:k];
  if([prefs boolForKey:fmt(@"awake.%@",k)]&&!self.awake[k])
   self.awake[k]=[NSProcessInfo.processInfo beginActivityWithOptions:NSActivityIdleDisplaySleepDisabled reason:@"DisplayKit"];
  NSWindow *shade=self.shades[k];
  for(NSScreen *s in NSScreen.screens)if([s.deviceDescription[@"NSScreenNumber"] isEqual:num])[shade setFrame:s.frame display:YES];
  if([self.known containsObject:k])continue;
  [self.known addObject:k];
  NSData *p=profile(d);
  if(jobEnabled()&&ruleKey(d))continue;
  if(p&&[prefs boolForKey:edidAutoKey(d)]&&[p isEqual:[prefs dataForKey:tested(d)]]){
   NSArray *dev=device(d,p);
   if(dev&&![p isEqual:dev[1]]){
    IOReturn r=IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)dev[0],1,(__bridge CFDataRef)p);
    if(r){[prefs setBool:NO forKey:edidAutoKey(d)];notice(fmt(L(@"Automatic EDID disabled after error 0x%x."),r));}
   }
  }
 }
 [self.paper refresh:nil];
 if(self.panel.settingsPanel.preferences.visible)[self.panel.settingsPanel reload];
 [self.known intersectSet:connected];
 for(NSString *k in self.awake.allKeys)
  if(![connected containsObject:k]||![prefs boolForKey:fmt(@"awake.%@",k)]){
   [NSProcessInfo.processInfo endActivity:self.awake[k]];[self.awake removeObjectForKey:k];
  }
 for(NSString *k in self.shades.allKeys)if(![connected containsObject:k]){
  [self.shades[k] orderOut:nil];[self.shades removeObjectForKey:k];
 }
}
-(BOOL)confirm:(NSString *)msg undo:(BOOL (^)(void))undo{
 self.pending=YES;
 NSAlert *a=[NSAlert new];a.messageText=msg;a.informativeText=L(@"If you don’t confirm, DisplayKit will try to undo the change in 20 seconds.");
 [a addButtonWithTitle:L(@"Keep")];[a addButtonWithTitle:L(@"Revert")];
 NSTimer *timer=[NSTimer timerWithTimeInterval:20 repeats:NO block:^(NSTimer *t){[NSApp abortModal];}];
 [NSRunLoop.mainRunLoop addTimer:timer forMode:NSModalPanelRunLoopMode];
 [NSApp activateIgnoringOtherApps:YES];
 NSInteger result=[a runModal];[timer invalidate];self.pending=NO;
 if(result==NSAlertFirstButtonReturn)return YES;
 if(!undo())notice(L(@"Could not revert the change. Reconnect the display or restart your Mac."));
 return NO;
}
-(BOOL)removeRule:(NSString *)identifier{
 if(!identifier)return YES;
 if(!storeRule(identifier,nil)){notice(L(@"Could not update the local profile."));return NO;}
 NSString *error=disableUnusedJob();
 if(error)notice(error);
 return YES;
}
-(BOOL)clearRule:(Display)d{
 NSString *k=ruleKey(d);
 if(!k)return YES;
 NSData *saved=rules()[k][@"edid"];
 if(saved&&![prefs dataForKey:fmt(@"edid.%@",key(d))])
  [prefs setObject:saved forKey:fmt(@"edid.%@",key(d))];
 return [self removeRule:k];
}
-(void)saveTarget:(Display)d{
 NSData *p=profile(d);
 NSString *identifier=identity(p);
 NSDictionary *existing=identifier?rules()[identifier]:nil;
 if(!confirmedProfile(d,p,existing)){
  notice(L(@"Import the EDID and confirm it with Test EDID before saving."));return;
 }
 if(findDisplay(p)!=d||CGDisplayIsInMirrorSet(d)||!device(d,p)){
  notice(L(@"Connect one uniquely identifiable display in extended mode."));return;
 }
 NSDictionary *mode=modeInfo(current(d));
 if(!validMode(mode)){notice(L(@"Could not read the current display mode."));return;}
 NSAlert *a=[NSAlert new];a.messageText=fmt(L(@"Save %@"),nameOf(d));
 a.informativeText=fmt(L(@"%@\nApply and Quit will use this mode and the confirmed EDID. %@"),modeTitle(mode),
  jobEnabled()?L(@"Automation is already enabled."):L(@"To automate this, enable Apply at Login and on Display Connection in the Apply and Quit menu."));
 [a addButtonWithTitle:L(@"Save")];[a addButtonWithTitle:L(@"Cancel")];
 if([a runModal]!=NSAlertFirstButtonReturn)return;
 if(findDisplay(p)!=d||CGDisplayIsInMirrorSet(d)||!sameMode(mode,modeInfo(current(d)))||!device(d,p)||
    ![p isEqual:profile(d)]||![(existing?:@{}) isEqual:(rules()[identifier]?:@{})]){
  notice(L(@"The connection or display mode changed. Try again."));return;
 }
 if(!storeRule(identifier,@{@"name":nameOf(d),@"edid":p,@"mode":mode})){
  notice(L(@"Could not save to Application Support."));return;
 }
 [prefs setBool:NO forKey:edidAutoKey(d)];
}
-(void)targetMenu:(NSMenu *)m display:(Display)d{
 NSString *k=ruleKey(d);
 NSDictionary *saved=k?rules()[k]:nil;
 if(saved)button(m,fmt(L(@"Saved · %@"),modeTitle(saved[@"mode"])),nil);
 button(m,L(@"Choose a mode in the display menu first"),nil);
 button(m,fmt(L(@"Save Current Mode · %@"),label(current(d))),^{[self saveTarget:d];});
 if(saved)button(m,L(@"Remove from Apply and Quit"),^{[self clearRule:d];});
}
-(void)edid:(Display)d on:(BOOL)on{
 NSString *autoName=edidAutoKey(d),*test=tested(d);
 NSData *p=on?profile(d):nil;
 if(!on&&![self clearRule:d])return;
 if(!on)[prefs setBool:NO forKey:autoName];
 NSArray *dev=device(d,p);
 if(!dev||(on&&!p)){notice(L(@"Could not identify a unique compatible external connection."));return;}
 id av=dev[0];
 IOReturn r=IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)av,on,(__bridge CFDataRef)p);
 if(r){[self.edidErrors addObject:key(d)];notice(fmt(L(@"EDID error 0x%x."),r));return;}
 [self.edidErrors removeObject:key(d)];
 if(on){
  [prefs setBool:NO forKey:autoName];
  if([self confirm:L(@"Keep this temporary EDID?") undo:^BOOL{
   id target=device(d,p).firstObject?:av;
   return !IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)target,0,NULL);
  }])[prefs setObject:p forKey:test];
 }
}
-(void)edidMenu:(NSMenu *)m display:(Display)d{
 NSData *p=profile(d);
 if(p){
  button(m,fmt(L(@"Local profile · %lu bytes"),(unsigned long)p.length),nil);
  button(m,L(@"Test EDID…"),^{[self edid:d on:YES];});
  if(jobEnabled()&&ruleKey(d))button(m,L(@"Managed by Apply and Quit"),nil);
  else if([p isEqual:[prefs dataForKey:tested(d)]])toggle(m,L(@"Apply at Launch, on Connection and on Wake"),edidAutoKey(d));
  else button(m,L(@"Confirm the profile to enable automation"),nil);
 }
 button(m,L(@"Restore EDID and Disable Automation"),^{[self edid:d on:NO];});
 divider(m);
 button(m,L(@"Import .bin Profile…"),^{
  NSOpenPanel *panel=NSOpenPanel.openPanel;
  if([panel runModal]!=NSModalResponseOK)return;
  NSData *data=[NSData dataWithContentsOfURL:panel.URL];
  if(!valid(data)||!device(d,data)){notice(L(@"The EDID is invalid or belongs to another display. DisplayKit checks the header, blocks, checksums and display identity."));return;}
  [prefs setBool:NO forKey:edidAutoKey(d)];
  if(![self clearRule:d])return;
  [prefs removeObjectForKey:tested(d)];
  [prefs setObject:data forKey:fmt(@"edid.%@",key(d))];
  notice(L(@"Profile saved. Choose Test EDID to activate it."));
 });
 button(m,L(@"Export Current EDID…"),^{
  NSData *data=device(d,nil).lastObject;
  if(!data){notice(L(@"Could not read the EDID."));return;}
  NSSavePanel *panel=NSSavePanel.savePanel;panel.nameFieldStringValue=@"monitor.bin";
  if([panel runModal]==NSModalResponseOK&&![data writeToURL:panel.URL atomically:YES])notice(L(@"Could not save the file."));
 });
 button(m,L(@"Forget Imported Profile"),^{
  if(![self clearRule:d])return;
  [prefs removeObjectForKey:fmt(@"edid.%@",key(d))];[prefs removeObjectForKey:tested(d)];[prefs setBool:NO forKey:edidAutoKey(d)];
 });
}
-(void)mode:(id)mode display:(Display)d{
 id old=current(d);
 if(!old||CGDisplaySetDisplayMode(d,MODE(mode),NULL)){notice(L(@"macOS rejected this display mode."));return;}
 [self confirm:L(@"Keep this display mode?") undo:^BOOL{return !CGDisplaySetDisplayMode(d,MODE(old),NULL);}];
}
-(void)modeMenu:(NSMenu *)m display:(Display)d{
 id cur=current(d);
 NSString *fav=fmt(@"favorites.%@",key(d));
 NSMutableArray *favorites=[[prefs arrayForKey:fav] mutableCopy]?:[NSMutableArray array];
 NSString *now=label(cur);
 button(m,now,nil);
 if(cur)button(m,[favorites containsObject:now]?L(@"★ Remove Current Mode from Favorites"):L(@"☆ Add Current Mode to Favorites"),^{
  if([favorites containsObject:now])[favorites removeObject:now];else [favorites addObject:now];
  [prefs setObject:favorites forKey:fav];
 });
 NSString *savedKey=ruleKey(d);
 NSDictionary *target=savedKey?rules()[savedKey][@"mode"]:nil;
 NSMenu *hi=section(m,@"HiDPI"),*normal=section(m,L(@"Standard Resolutions"));
 for(id obj in modes(d)){
  NSString *name=label(obj);
  NSMenu *sub=retina(obj)?hi:normal;
  if([sub itemWithTitle:name])continue;
  Action change=^{[self mode:obj display:d];};
  button(sub,name,change).state=[name isEqual:now];
  if([favorites containsObject:name])button(m,fmt(@"★ %@",name),change);
  else if(target&&sameMode(target,modeInfo(obj)))button(m,fmt(L(@"Saved · %@"),name),change);
 }
 for(NSMenu *sub in @[hi,normal])if(!sub.numberOfItems)button(sub,L(@"No modes available"),nil);
}
-(void)virtualWidth:(int)w height:(int)h hz:(double)hz{
 CGVirtualDisplay *v=createVirtual(w,h,hz,++self.serial);
 if(!v||!v.displayID){notice(L(@"macOS rejected this virtual display. Try a lower resolution or refresh rate."));return;}
 self.virtuals[@(v.displayID)]=v;
}
-(void)virtualMenu:(NSMenu *)m{
 for(NSNumber *size in @[@1280,@1600,@1920,@2048,@2304,@2560]){
  int w=size.intValue,h=w*9/16;
  button(m,fmt(@"%d × %d  ·  60 Hz",w,h),^{[self virtualWidth:w height:h hz:60];});
 }
 button(m,L(@"Custom Size and Refresh Rate…"),^{
  NSString *input=ask(L(@"Logical width, height and refresh rate (Hz)"),@"1920 1080 144");
  if(!input)return;
  int w,h;double hz;char extra;
  if(sscanf(input.UTF8String,"%d %d %lf %c",&w,&h,&hz,&extra)!=3){notice(L(@"Enter three numbers separated by spaces."));return;}
  [self virtualWidth:w height:h hz:hz];
 });
 for(NSNumber *num in self.virtuals.allKeys){
  button(m,fmt(L(@"Delete %@ · %u"),nameOf(num.unsignedIntValue),num.unsignedIntValue),^{
   for(NSNumber *other in screens())if(CGDisplayMirrorsDisplay(other.unsignedIntValue)==num.unsignedIntValue)
    if(!mirror(other.unsignedIntValue,0)){notice(L(@"Turn off mirroring first."));return;}
   [self.virtuals removeObjectForKey:num];
  });
 }
}
-(void)shade:(Display)d opacity:(double)alpha warm:(BOOL)warm{
 NSString *k=key(d);[self.shades[k] orderOut:nil];[self.shades removeObjectForKey:k];
 if(!alpha)return;
 for(NSScreen *s in NSScreen.screens)if([s.deviceDescription[@"NSScreenNumber"] unsignedIntValue]==d){
  NSWindow *window=visualWindow(s);
  window.backgroundColor=warm?[NSColor colorWithRed:1 green:.42 blue:.05 alpha:1]:NSColor.blackColor;
  window.alphaValue=alpha;
  if(!self.paper.paused)[window orderFrontRegardless];
  self.shades[k]=window;
 }
}
-(void)displayMenu:(NSMenu *)m display:(Display)d{
 if(!CGDisplayIsBuiltin(d)&&!self.virtuals[@(d)]&&CGDisplayVendorNumber(d)&&CGDisplayModelNumber(d)){
  button(m,L(@"Advanced HiDPI"),^{[[DKScalingEditor new] edit:d];});
 }
 [self modeMenu:m display:d];
 if(!CGDisplayIsBuiltin(d)&&!self.virtuals[@(d)]){
  [self edidMenu:section(m,@"EDID") display:d];
  [self targetMenu:section(m,L(@"Apply and Quit")) display:d];
 }
 NSMenu *mirrorMenu=section(m,L(@"Mirroring"));
 Display old=CGDisplayMirrorsDisplay(d);
 for(NSNumber *n in [@[@0] arrayByAddingObjectsFromArray:screens()]){
  Display source=n.unsignedIntValue;
  if(source==d||(!source&&!old)||(source&&CGDisplayMirrorsDisplay(source)))continue;
  button(mirrorMenu,source?fmt(L(@"Mirror %@ · %u"),nameOf(source),source):L(@"Stop Mirroring"),^{
   if(!mirror(d,source)){notice(L(@"macOS rejected this mirroring configuration."));return;}
   [self confirm:L(@"Keep this mirroring configuration?") undo:^BOOL{return mirror(d,old);}];
  }).state=old==source;
 }
 if(!mirrorMenu.numberOfItems)button(mirrorMenu,L(@"Create or connect another display"),nil);
 NSMenu *light=section(m,L(@"Software Dimming and Tint"));
 for(int i=0;i<5;i++){
  int percent=i*15;
  button(light,i?fmt(L(@"Dim by %d%%"),percent):L(@"Reset Image"),^{
   [self shade:d opacity:percent/100. warm:NO];
   if([prefs boolForKey:@"syncShade"])for(NSNumber *other in screens())
    if(other.unsignedIntValue!=d)[self shade:other.unsignedIntValue opacity:percent/100. warm:NO];
  });
 }
 button(light,L(@"Warm Tint"),^{[self shade:d opacity:.14 warm:YES];});
 toggle(light,L(@"Sync Dimming Across Displays"),@"syncShade");
 NSString *awake=fmt(@"awake.%@",key(d));
 button(m,L(@"Prevent Display Sleep While Connected"),^{
  [prefs setBool:![prefs boolForKey:awake] forKey:awake];[self refresh:nil];
 }).state=[prefs boolForKey:awake];
 NSMenu *pip=section(m,L(@"Picture in Picture"));
 for(NSNumber *fps in @[@15,@30,@60])button(pip,fmt(L(@"Open at %@ fps"),fps),^{
  [self.preview stop];self.preview=[Preview new];
  [self.preview start:d fps:fps.intValue cursor:![prefs boolForKey:@"hideCursor"]];
 });
 button(pip,L(@"Crop Region at 30 fps…"),^{
  NSString *input=ask(L(@"X, Y, width and height in points"),@"0 0 960 540");
  if(!input)return;
  int x,y,w,h;char extra;
  if(sscanf(input.UTF8String,"%d %d %d %d %c",&x,&y,&w,&h,&extra)!=4||x<0||y<0||w<2||h<2){notice(L(@"Invalid region."));return;}
  [self.preview stop];self.preview=[Preview new];self.preview.crop=CGRectMake(x,y,w,h);
  [self.preview start:d fps:30 cursor:![prefs boolForKey:@"hideCursor"]];
 });
 toggle(pip,L(@"Hide Pointer in Video"),@"hideCursor");
 button(m,L(@"Signal Information"),^{
  id obj=current(d);
  if(obj)notice(fmt(L(@"%@\n%@\nRender buffer %zu × %zu\nVendor %04X · model %04X\n%lu macOS modes"),nameOf(d),label(obj),CGDisplayModeGetPixelWidth(MODE(obj)),CGDisplayModeGetPixelHeight(MODE(obj)),CGDisplayVendorNumber(d),CGDisplayModelNumber(d),(unsigned long)modes(d).count));
 });
}
-(NSDictionary *)snapshot{
 NSMutableDictionary *result=[NSMutableDictionary dictionary];
 for(NSNumber *n in screens()){
  Display d=n.unsignedIntValue;NSString *k=key(d);id mode=current(d);
  if(!mode||result[k]||CGDisplayIsInMirrorSet(d))return nil;
  CGPoint p=CGDisplayBounds(d).origin;
  result[k]=@{@"x":@(p.x),@"y":@(p.y),@"mode":label(mode)};
 }
 return result.count?result:nil;
}
-(BOOL)restore:(NSDictionary *)layout{
 NSArray *ids=screens();
 if(!ids.count||layout.count!=ids.count)return NO;
 CGDisplayConfigRef conf;if(CGBeginDisplayConfiguration(&conf))return NO;
 for(NSNumber *n in ids){
  Display d=n.unsignedIntValue;NSDictionary *info=layout[key(d)];
  id mode=nil;
  for(id obj in modes(d))if([label(obj) isEqual:info[@"mode"]]){mode=obj;break;}
  if(!mode||CGConfigureDisplayWithDisplayMode(conf,d,MODE(mode),NULL)||
     CGConfigureDisplayOrigin(conf,d,[info[@"x"] intValue],[info[@"y"] intValue])){
   CGCancelDisplayConfiguration(conf);return NO;
  }
 }
 return !CGCompleteDisplayConfiguration(conf,kCGConfigureForSession);
}
-(void)loadSlot:(unsigned)slot{
 if(self.pending)return;
 NSDictionary *old=[self snapshot],*saved=[prefs dictionaryForKey:fmt(@"layout.%u",slot)];
 if(!old||![self restore:saved]){notice(L(@"Check the connected displays and available modes, and make sure mirroring is off."));return;}
 [self confirm:L(@"Keep this layout and display modes?") undo:^BOOL{return [self restore:old];}];
}
-(void)menuNeedsUpdate:(NSMenu *)menu{
 [menu removeAllItems];
 if(self.pending){button(menu,L(@"Waiting for confirmation…"),nil);return;}
 button(menu,@"DisplayKit   /   0.5.0 beta",nil);
 for(NSNumber *num in screens()){
  Display d=num.unsignedIntValue;
  [self displayMenu:section(menu,fmt(@"%@  ·  %u",nameOf(d),d)) display:d];
 }
 divider(menu);
 [self virtualMenu:section(menu,L(@"Virtual HiDPI Displays"))];
 NSMenu *layouts=section(menu,L(@"Desktop Profiles"));
 for(unsigned i=1;i<=3;i++){
  NSString *k=fmt(@"layout.%u",i);
  if([prefs dictionaryForKey:k])button(layouts,fmt(L(@"Apply Profile %u   ⌃⌥⌘%u"),i,i),^{[self loadSlot:i];});
  button(layouts,fmt(L(@"Save Desktop to Profile %u"),i),^{
   if([prefs dictionaryForKey:k]){
    NSAlert *alert=[NSAlert new];alert.messageText=fmt(L(@"Replace profile %u?"),i);
    [alert addButtonWithTitle:L(@"Cancel")];[alert addButtonWithTitle:L(@"Replace Profile")];
    if([alert runModal]!=NSAlertSecondButtonReturn)return;
   }
   NSDictionary *data=[self snapshot];
   if(data)[prefs setObject:data forKey:k];else notice(L(@"Displays must be uniquely identifiable and in extended mode."));
  });
 }
 button(layouts,L(@"Enable Global Shortcuts ⌃⌥⌘1–3"),^{
  [prefs setBool:![prefs boolForKey:@"keys"] forKey:@"keys"];[self registerKeys];
 }).state=[prefs boolForKey:@"keys"];
 NSMenu *windows=section(menu,L(@"Window Capture"));
 for(NSNumber *fps in @[@15,@30,@60])button(windows,fmt(L(@"Choose Window · %@ fps…"),fps),^{
  [self.preview stop];self.preview=[Preview new];
  [self.preview start:0 fps:fps.intValue cursor:![prefs boolForKey:@"hideCursor"]];
 });
 if(self.preview.window.visible){
  button(menu,L(@"Rotate Video 90°"),^{self.preview.rotation=(self.preview.rotation+1)%4;[self.preview transformVideo];});
  button(menu,L(@"Full Screen"),^{[self.preview.window toggleFullScreen:nil];});
  button(menu,L(@"Flip Video Horizontally"),^{
   self.preview.flipped=!self.preview.flipped;[self.preview transformVideo];
  });
  button(menu,L(@"Toggle Fit and Stretch"),^{
   AVSampleBufferDisplayLayer *l=self.preview.layer;
   l.videoGravity=[l.videoGravity isEqual:AVLayerVideoGravityResize]?AVLayerVideoGravityResizeAspect:AVLayerVideoGravityResize;
  });
  button(menu,L(@"Close Video"),^{[self.preview stop];});
 }
 divider(menu);
 SMAppService *login=SMAppService.mainAppService;
 BOOL enabled=login.status==SMAppServiceStatusEnabled||login.status==SMAppServiceStatusRequiresApproval;
 BOOL automatic=jobEnabled();
 {
  NSMenu *autoMenu=section(menu,L(@"Apply and Quit"));
  NSDictionary *saved=rules();
  if(!saved.count)button(autoMenu,L(@"Save a mode from your display menu"),nil);
  for(NSString *k in [saved.allKeys sortedArrayUsingSelector:@selector(compare:)]){
   NSDictionary *rule=saved[k];
   NSMenu *sub=section(autoMenu,fmt(@"%@ · %@",rule[@"name"],modeTitle(rule[@"mode"])));
   button(sub,fmt(L(@"Serial · …%@"),[k substringFromIndex:k.length-4]),nil);
   button(sub,L(@"Remove from Apply and Quit"),^{[self removeRule:k];});
  }
  divider(autoMenu);
  if(saved.count||automatic)button(autoMenu,L(@"Apply at Login and on Display Connection"),^{
   NSString *error=configureJob(!automatic);
   if(!automatic&&jobEnabled()&&enabled){
    NSError *err=nil;
    if(![login unregisterAndReturnError:&err])notice(err.localizedDescription);
   }
   if(error)notice(error);
  }).state=automatic;
  if(automatic&&!jobLoaded()){
   button(autoMenu,L(@"Pending · Retry Registration"),^{
    NSString *error=configureJob(YES);if(error)notice(error);
   });
  }else if(automatic)button(autoMenu,L(@"Trigger registered with macOS"),nil);
  if(saved.count)button(autoMenu,L(@"Apply Now and Quit"),^{
   if(![self canQuit])return;
   NSTask *worker=[NSTask new];
   worker.executableURL=NSBundle.mainBundle.executableURL;worker.arguments=@[@"--apply-profiles"];
   NSError *err=nil;
   if(![worker launchAndReturnError:&err]){notice(err.localizedDescription);return;}
   [self.preview stop];[NSApp terminate:nil];
  });
  NSArray *entries=[prefs arrayForKey:@"lastTriggerEntries"];
  NSString *last=entries.count?triggerSummary(entries):[prefs stringForKey:@"lastTrigger"];
  if(last){
   NSDate *date=[prefs objectForKey:@"lastTriggerDate"];
   button(autoMenu,fmt(@"%@ · %@",[NSDateFormatter localizedStringFromDate:date dateStyle:NSDateFormatterShortStyle timeStyle:NSDateFormatterShortStyle],last),nil);
  }
 }
 if(!automatic||enabled)button(menu,L(@"Open at Login"),^{
  NSError *err=nil;
  BOOL ok=enabled?[login unregisterAndReturnError:&err]:[login registerAndReturnError:&err];
  if(!ok)notice(err.localizedDescription?:L(@"macOS could not update the login item."));
  else if(login.status==SMAppServiceStatusRequiresApproval)[SMAppService openSystemSettingsLoginItems];
 }).state=enabled;
 NSMenu *language=section(menu,L(@"Language"));
 NSDictionary *titles=@{@"system":L(@"Use System Language"),@"es":@"Español",@"en":@"English"};
 for(NSString *code in @[@"system",@"es",@"en"]){
  button(language,titles[code],^{
   if([code isEqual:@"system"])[prefs removeObjectForKey:@"DisplayKitLanguage"];
   else [prefs setObject:code forKey:@"DisplayKitLanguage"];
  }).state=[languageChoice() isEqual:code];
 }
 button(menu,L(@"About DisplayKit"),^{
  [NSApp activateIgnoringOtherApps:YES];
  [NSApp orderFrontStandardAboutPanel:nil];
 });
 button(menu,L(@"Quit DisplayKit"),^{[self quitWithoutApplying];});
}
@end
static OSStatus hotkey(EventHandlerCallRef handler,EventRef event,void *context){
 EventHotKeyID k;
 if(GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,NULL,sizeof(k),NULL,&k)||k.signature!='DKIT')return eventNotHandledErr;
 if(k.id==4){[controller.paper toggle];return noErr;}
 [controller loadSlot:k.id];return noErr;
}
int main(int argc,char **argv){@autoreleasepool{
 if(argc>=2&&!strcmp(argv[1],"--language")){
  puts(L(@"Apply and Quit").UTF8String);return 0;
 }
 if(argc==2&&!strcmp(argv[1],"--trigger"))return triggerMain();
 if(argc==2&&!strcmp(argv[1],"--apply-profiles"))return applyProfiles(NO);
 if(argc==2&&!strcmp(argv[1],"--profiles")){
  for(NSDictionary *r in rules().allValues)puts(modeTitle(r[@"mode"]).UTF8String);
  return 0;
 }
 if(argc==3&&!strcmp(argv[1],"--check")){
  NSData *p=[NSData dataWithContentsOfFile:[NSString stringWithUTF8String:argv[2]]];
  if(!valid(p))return 1;
  puts("EDID OK");return 0;
 }
 if(argc==2&&!strcmp(argv[1],"--list")){
  for(NSNumber *n in screens()){
   Display d=n.unsignedIntValue;
   printf("%u %s\n",d,label(current(d)).UTF8String);
   for(id obj in modes(d))printf("  %s\n",label(obj).UTF8String);
  }
  return 0;
 }
 [NSApplication sharedApplication];
 controller=[Controller new];[controller start];[NSApp run];
}return 0;}
