#import "ModePicker.h"

@interface DKCanvas:NSView
@end
@implementation DKCanvas
-(BOOL)isFlipped{return YES;}
@end

// Render symbols independently of NSButtonCell's text line box at 1x and 2x.
@interface DKSymbol:NSImageView
@end
@implementation DKSymbol
-(NSView *)hitTest:(NSPoint)point{return nil;}
@end

// Keep native switch input, focus and accessibility, including in inactive popovers.
@interface DKActiveTrack:NSView
@property BOOL enabled;
@end
@implementation DKActiveTrack
-(NSView *)hitTest:(NSPoint)point{return nil;}
-(void)drawRect:(NSRect)dirty{

 NSRect track=self.bounds;
 [[NSColor.systemBlueColor colorWithAlphaComponent:self.enabled?1:.5]setFill];
 [[NSBezierPath bezierPathWithRoundedRect:track xRadius:12 yRadius:12]fill];
 [NSColor.whiteColor setFill];
 [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(NSMaxX(track)-34,NSMinY(track)+2,32,20) xRadius:10 yRadius:10]fill];
}
@end

#import "ScalingEditor.h"

@interface DKButton:NSButton
@property(copy) Action handler;
@property BOOL primary,hasArrow;
@property(strong) DKSymbol *powerIcon;
@end
@implementation DKButton
-(void)enableQuitHover{
 for(NSView *view in self.subviews)if([view isKindOfClass:DKSymbol.class])self.powerIcon=(DKSymbol *)view;
 [self addTrackingArea:[[NSTrackingArea alloc]initWithRect:NSZeroRect
  options:NSTrackingMouseEnteredAndExited|NSTrackingActiveAlways|NSTrackingInVisibleRect
  owner:self userInfo:nil]];
}
-(void)mouseEntered:(NSEvent *)event{self.powerIcon.contentTintColor=NSColor.systemRedColor;}
-(void)mouseExited:(NSEvent *)event{self.powerIcon.contentTintColor=NSColor.labelColor;}
-(void)drawRect:(NSRect)dirty{
 if(!self.primary){
  if(self.highlighted){
   [NSColor.quaternaryLabelColor setFill];
   [[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:8 yRadius:8]fill];
  }
  if(self.title.length){
   NSDictionary *attrs=@{NSFontAttributeName:self.font,NSForegroundColorAttributeName:NSColor.labelColor};
   NSRect r=[self.title boundingRectWithSize:NSMakeSize(NSWidth(self.bounds)-(self.hasArrow?56:36),CGFLOAT_MAX)
    options:NSStringDrawingUsesLineFragmentOrigin attributes:attrs];
   r.origin=NSMakePoint(32,floor((NSHeight(self.bounds)-ceil(r.size.height))/2));
   r.size=NSMakeSize(NSWidth(self.bounds)-(self.hasArrow?56:36),ceil(r.size.height));
   [self.title drawWithRect:r options:NSStringDrawingUsesLineFragmentOrigin attributes:attrs];
  }
  return;
 }
 NSColor *color=NSColor.controlAccentColor;
 [(self.highlighted?[color shadowWithLevel:.2]:color) setFill];
 [[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:21 yRadius:21]fill];
 NSDictionary *attrs=@{NSFontAttributeName:self.font,NSForegroundColorAttributeName:NSColor.whiteColor};
 NSString *text=[@"✓  " stringByAppendingString:self.title];
 NSSize size=[text sizeWithAttributes:attrs];
 [text drawAtPoint:NSMakePoint(round((self.bounds.size.width-size.width)/2),round((self.bounds.size.height-size.height)/2)) withAttributes:attrs];
}
-(void)invoke:(id)sender{Action a=self.handler;if(a)a();}
@end

static NSImage *glyph(NSString *symbol){
 return [[NSImage imageWithSystemSymbolName:symbol accessibilityDescription:nil]
  imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithPointSize:15 weight:NSFontWeightMedium]];
}
static NSImage *displayArt(CGFloat aspect,BOOL laptop,BOOL virtualDisplay){
 return [NSImage imageWithSize:NSMakeSize(86,62) flipped:NO drawingHandler:^BOOL(NSRect bounds){
  CGFloat width=MIN(78,48*aspect),height=width/aspect;
  NSRect panel=NSMakeRect((86-width)/2,33-height/2,width,height);
  if(virtualDisplay){
   [NSColor.secondaryLabelColor setStroke];
   [[NSBezierPath bezierPathWithRoundedRect:NSOffsetRect(panel,3,4) xRadius:4 yRadius:4]stroke];
  }
  NSGradient *metal=[[NSGradient alloc]initWithStartingColor:NSColor.darkGrayColor endingColor:NSColor.lightGrayColor];
  if(!laptop&&!virtualDisplay){
   [metal drawInRect:NSMakeRect(38,NSMinY(panel)-6,10,7) angle:90];
   [metal drawInRect:NSMakeRect(29,NSMinY(panel)-7,28,2) angle:90];
  }
  if(laptop)[metal drawInRect:NSMakeRect(NSMinX(panel)-4,NSMinY(panel)-2,width+8,3) angle:90];
  [NSColor.blackColor setFill];
  [[NSBezierPath bezierPathWithRoundedRect:panel xRadius:4 yRadius:4]fill];
  [NSGraphicsContext saveGraphicsState];
  [[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(panel,2,2) xRadius:2 yRadius:2]addClip];
  NSGradient *sky=[[NSGradient alloc]initWithColors:@[NSColor.systemCyanColor,NSColor.systemBlueColor,NSColor.systemIndigoColor]];
  [sky drawInRect:panel angle:62];
  NSBezierPath *wave=[NSBezierPath bezierPath];
  [wave moveToPoint:NSMakePoint(NSMinX(panel),NSMidY(panel))];
  [wave curveToPoint:NSMakePoint(NSMaxX(panel),NSMidY(panel)+height*.22)
    controlPoint1:NSMakePoint(38,NSMinY(panel)-8) controlPoint2:NSMakePoint(54,NSMaxY(panel))];
  [wave lineToPoint:NSMakePoint(NSMaxX(panel),NSMinY(panel))];
  [wave lineToPoint:panel.origin];[wave closePath];
  [[[NSGradient alloc]initWithStartingColor:NSColor.systemIndigoColor endingColor:NSColor.systemPinkColor] drawInBezierPath:wave angle:20];
  [[NSColor.whiteColor colorWithAlphaComponent:.52] setStroke];[wave stroke];
  [NSGraphicsContext restoreGraphicsState];return YES;
 }];
}

@interface DKPanel:NSViewController
@property BOOL settings;
@property(strong) NSScrollView *scroll;
@property(strong) DKCanvas *canvas;
@property(strong) NSMutableArray<NSString *> *path;
@property(strong) NSMenu *model;
@property(strong) NSPopover *popover;
@property(strong) NSWindow *preferences;
@property(strong) DKPanel *settingsPanel;
@property CGFloat y;
@property Display selected;
@property(strong) NSDictionary *alternate;
@property(copy) NSString *displayKey;
-(void)reload;
-(void)openSettings;
@end

@implementation DKPanel
-(void)loadView{
 self.path=[NSMutableArray array];
 self.scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(0,0,368,500)];
 self.scroll.drawsBackground=NO;self.scroll.hasVerticalScroller=YES;self.scroll.autohidesScrollers=YES;
 self.scroll.scrollerStyle=NSScrollerStyleOverlay;
 if(self.settings){
  self.scroll.drawsBackground=YES;self.scroll.backgroundColor=NSColor.windowBackgroundColor;
  self.view=self.scroll;
  return;
 }
 NSView *surface=nil;
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 260000
 if(@available(macOS 26.0,*)){
  if(!NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceTransparency){
   NSGlassEffectView *glass=[[NSGlassEffectView alloc]initWithFrame:self.scroll.frame];
   glass.cornerRadius=22;glass.contentView=self.scroll;surface=glass;
  }
 }
#endif
 if(!surface){
  NSVisualEffectView *blur=[[NSVisualEffectView alloc]initWithFrame:self.scroll.frame];
  blur.material=NSVisualEffectMaterialPopover;blur.state=NSVisualEffectStateActive;
  [blur addSubview:self.scroll];surface=blur;
 }
 self.scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
 self.view=surface;
}
-(void)cancelOperation:(id)sender{
 if(self.settings)[self.preferences close];else [self.popover performClose:sender];
}
-(void)toggle:(NSButton *)sender{
 if(self.popover.shown){[self.popover performClose:nil];return;}
 if(!self.popover){
  self.popover=[NSPopover new];self.popover.behavior=NSPopoverBehaviorTransient;
  self.popover.contentViewController=self;
 }
 self.popover.animates=!NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
 [self.path removeAllObjects];[self reload];
 [self.popover showRelativeToRect:sender.bounds ofView:sender preferredEdge:NSMinYEdge];
}
-(void)openSettings{
 [self.popover performClose:nil];
 if(!self.settingsPanel){
  self.settingsPanel=[DKPanel new];self.settingsPanel.settings=YES;
  NSWindow *w=[NSWindow windowWithContentViewController:self.settingsPanel];
  w.styleMask=NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable;
  w.releasedWhenClosed=NO;self.settingsPanel.preferences=w;
 }
 [self.settingsPanel.path removeAllObjects];[self.settingsPanel reload];
 [self.settingsPanel.preferences center];
 [NSApp activateIgnoringOtherApps:YES];[self.settingsPanel.preferences makeKeyAndOrderFront:nil];
}
-(NSTextField *)text:(NSString *)value frame:(NSRect)frame size:(CGFloat)size bold:(BOOL)bold{
 NSTextField *f=[NSTextField labelWithString:value];f.frame=frame;
 f.font=[NSFont systemFontOfSize:size weight:bold?NSFontWeightSemibold:NSFontWeightRegular];
 f.lineBreakMode=NSLineBreakByTruncatingTail;f.toolTip=value;
 [self.canvas addSubview:f];return f;
}
-(DKButton *)make:(NSString *)title icon:(NSString *)icon frame:(NSRect)frame action:(Action)action{
 DKButton *b=[[DKButton alloc]initWithFrame:frame];b.title=title;b.bordered=NO;
 b.font=[NSFont systemFontOfSize:13 weight:NSFontWeightMedium];b.alignment=NSTextAlignmentLeft;
 b.target=b;b.action=@selector(invoke:);b.handler=action;
 if(icon){
  DKSymbol *symbol=[[DKSymbol alloc]initWithFrame:NSMakeRect(title.length?0:floor((frame.size.width-22)/2),floor((frame.size.height-22)/2),22,22)];
  symbol.image=glyph(icon);symbol.imageScaling=NSImageScaleProportionallyDown;
  symbol.contentTintColor=NSColor.labelColor;
  [symbol setAccessibilityElement:NO];[b addSubview:symbol];
 }
 b.cell.lineBreakMode=NSLineBreakByTruncatingTail;
 [self.canvas addSubview:b];return b;
}
-(void)line{
 NSBox *bar=[[NSBox alloc]initWithFrame:NSMakeRect(18,self.y+6,332,1)];
 bar.boxType=NSBoxSeparator;[self.canvas addSubview:bar];self.y+=13;
}
-(void)note:(NSString *)message{
 NSTextField *f=[NSTextField wrappingLabelWithString:message];f.font=[NSFont systemFontOfSize:12];
 f.textColor=NSColor.secondaryLabelColor;f.preferredMaxLayoutWidth=324;
 CGFloat h=ceil(f.intrinsicContentSize.height);
 f.frame=NSMakeRect(22,self.y+6,324,h);self.y+=h+12;[self.canvas addSubview:f];
}
-(void)row:(NSString *)title symbol:(NSString *)icon next:(BOOL)next action:(Action)action{
 CGFloat width=next?308:328;
 NSFont *font=[NSFont systemFontOfSize:13 weight:NSFontWeightMedium];
 NSRect label=[title boundingRectWithSize:NSMakeSize(width-36,CGFLOAT_MAX)
  options:NSStringDrawingUsesLineFragmentOrigin attributes:@{NSFontAttributeName:font}];
 CGFloat height=MAX(36,ceil(label.size.height)+14);
 DKButton *b=[self make:title icon:icon frame:NSMakeRect(20,self.y,width,height) action:action];
 b.toolTip=title;b.accessibilityLabel=title;
 if(next){
  DKSymbol *arrow=[[DKSymbol alloc]initWithFrame:NSMakeRect(310,floor((height-20)/2),18,20)];
  arrow.image=glyph(@"chevron.right");arrow.contentTintColor=NSColor.secondaryLabelColor;
  [arrow setAccessibilityElement:NO];[b addSubview:arrow];
  b.hasArrow=YES;b.frame=NSMakeRect(20,self.y,328,height);
 }
 self.y+=height;
}
-(void)navigate:(NSString *)title symbol:(NSString *)symbol{
 __weak DKPanel *weak=self;
 [self row:title symbol:symbol next:YES action:^{
  [weak.path addObject:title];[weak reload];
 }];
}
-(void)execute:(NSMenuItem *)item{
 if(controller.pending)return;
 if(self.selected&&(!CGDisplayIsOnline(self.selected)||![key(self.selected) isEqual:self.displayKey])){
  [self.path removeAllObjects];[self reload];return;
 }
 [controller run:item];
 if(self.settings||self.popover.shown)[self reload];
}
-(void)renderMenu:(NSMenu *)menu{
 __weak DKPanel *weak=self;
 for(NSMenuItem *i in menu.itemArray){
  if([self.path.lastObject isEqual:L(@"More Options")]&&
     ([menu indexOfItem:i]<[menu indexOfItemWithTitle:L(@"Window Capture")]||[i.title isEqual:L(@"Apply and Quit")]))continue;
  if(i.separatorItem){[self line];continue;}
  if([i.title isEqual:L(@"Advanced HiDPI")]){
   [self row:i.title symbol:@"slider.horizontal.3" next:NO action:^{[weak execute:i];}];continue;
  }
  if(i.submenu){[self navigate:i.title symbol:@"folder"];continue;}
  if(!i.action){[self note:i.title];continue;}
  [self row:i.title symbol:i.state==NSControlStateValueOn?@"checkmark.circle.fill":@"circle" next:NO action:^{[weak execute:i];}];
 }
}
-(void)selectDisplay:(NSPopUpButton *)picker{
 Display d=[picker.selectedItem.representedObject unsignedIntValue];
 if(CGDisplayIsOnline(d))[prefs setObject:key(d) forKey:@"panel.display"];
 self.selected=d;[self.path removeAllObjects];[self reload];
}
-(void)changeMode:(NSControl *)control{
 NSDictionary *requested=[control isKindOfClass:NSPopUpButton.class]?[(NSPopUpButton *)control selectedItem].representedObject:self.alternate;
 Display d=self.selected;
 if(!controller.pending&&CGDisplayIsOnline(d)&&[key(d) isEqual:self.displayKey]){
  for(id m in modes(d))if([modeInfo(m) isEqual:requested]){
   if(!sameMode(requested,modeInfo(current(d))))[controller mode:m display:d];
   break;
  }
 }
 [self reload];
}
-(void)picker:(NSString *)title items:(NSArray *)items current:(NSDictionary *)active rates:(BOOL)rates{
 [self text:title frame:NSMakeRect(22,self.y+9,132,22) size:14 bold:NO];
 NSPopUpButton *p=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(162,self.y+3,186,30) pullsDown:NO];
 p.accessibilityLabel=title;
 NSArray *favorites=[prefs arrayForKey:fmt(@"favorites.%@",self.displayKey)];
 NSMutableSet *marked=[NSMutableSet set];
 if(favorites.count)for(id obj in modes(self.selected)){
  if([favorites containsObject:label(obj)])[marked addObject:modeInfo(obj)];
 }
 for(NSDictionary *m in items){
  [p addItemWithTitle:rates?rateText([m[@"hz"] doubleValue]):sizeTitle(m)];
  p.lastItem.representedObject=m;
  if([marked containsObject:m])p.lastItem.image=glyph(@"star.fill");
  if([m isEqual:active])[p selectItem:p.lastItem];
 }
 p.enabled=items.count>1;p.target=self;p.action=@selector(changeMode:);
 [self.canvas addSubview:p];self.y+=37;
}
-(void)overview:(NSArray *)ids{
 Display d=self.selected;
 id obj=current(d);
 if(!obj){[self note:L(@"No mode")];return;}
 NSDictionary *active=modeInfo(obj);
 BOOL laptop=CGDisplayIsBuiltin(d),virt=controller.virtuals[@(d)]!=nil;
 CGFloat ratio=[active[@"width"] doubleValue]/MAX(1.,[active[@"height"] doubleValue]);
 NSImageView *art=[NSImageView imageViewWithImage:displayArt(MAX(.35,MIN(3.8,ratio)),laptop,virt)];
 art.frame=NSMakeRect(14,self.y+4,86,62);
 NSString *kind=laptop?L(@"Built-in Display"):virt?L(@"Virtual Display"):ratio>2?L(@"Ultrawide Display"):L(@"External Display");
 art.accessibilityLabel=kind;[self.canvas addSubview:art];
 NSPopUpButton *p=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(105,self.y+1,245,28) pullsDown:NO];
 p.bordered=NO;p.font=[NSFont boldSystemFontOfSize:16];p.accessibilityLabel=L(@"Display");
 for(NSNumber *num in ids){
  Display other=num.unsignedIntValue;NSString *title=nameOf(other);
  if([p itemWithTitle:title])title=fmt(@"%@ · %u",title,other);
  [p addItemWithTitle:title];p.lastItem.representedObject=num;
  if(other==d)[p selectItem:p.lastItem];
 }
 p.target=self;p.action=@selector(selectDisplay:);[self.canvas addSubview:p];
 NSString *status=fmt(@"%@  ·  %@",scaledMode(active)?@"HiDPI":kind,rateText([active[@"hz"] doubleValue]));NSColor *color=NSColor.secondaryLabelColor;
 if(!laptop&&!virt){
  NSData *saved=profile(d),*read=device(d,nil).lastObject;
  if(!read)status=L(@"EDID unavailable");
  else if([saved isEqual:read]){status=L(@"EDID active");color=NSColor.systemGreenColor;}
  else if(saved){status=L(@"EDID pending");color=NSColor.systemOrangeColor;}
  else status=L(@"No custom profile");
  if([controller.edidErrors containsObject:key(d)]&&![saved isEqual:read]){
   status=L(@"EDID error");color=NSColor.systemRedColor;
  }
 }
 [self text:fmt(@"●  %@",status) frame:NSMakeRect(111,self.y+31,237,19) size:12 bold:YES].textColor=color;
 [self text:fmt(@"%@ × %@ px",active[@"pixelsWide"],active[@"pixelsHigh"]) frame:NSMakeRect(111,self.y+50,237,17) size:11 bold:NO].textColor=NSColor.secondaryLabelColor;
 self.y+=73;[self line];
 NSMutableArray *all=[NSMutableArray arrayWithObject:active];
 for(id m in modes(d))[all addObject:modeInfo(m)];
 BOOL hi=scaledMode(active);
 [self picker:L(@"Resolution") items:choices(all,active,hi,NO) current:active rates:NO];
 [self picker:L(@"Refresh Rate") items:choices(all,active,hi,YES) current:active rates:YES];
 [self text:@"HiDPI" frame:NSMakeRect(22,self.y+9,150,22) size:14 bold:NO];
 NSSwitch *toggle=[[NSSwitch alloc]initWithFrame:NSMakeRect(296,self.y+5,54,26)];
 self.alternate=densityTarget(choices(all,active,!hi,NO),active);
 toggle.state=hi;toggle.enabled=self.alternate!=nil;toggle.action=@selector(changeMode:);toggle.target=self;
 toggle.accessibilityLabel=@"HiDPI";toggle.toolTip=self.alternate?modeTitle(self.alternate):L(@"No modes available");
 [self.canvas addSubview:toggle];
 if(hi&&toggle.enabled){
  DKActiveTrack *track=[[DKActiveTrack alloc]initWithFrame:NSMakeRect(296,self.y+6,54,24)];
  track.enabled=toggle.enabled;
  [track setAccessibilityElement:NO];
  [self.canvas addSubview:track];
 }
 self.y+=36;[self line];
}
-(void)dim:(NSSlider *)slider{
 if(!CGDisplayIsOnline(self.selected)||![key(self.selected) isEqual:self.displayKey])return;
 for(NSNumber *n in screens())if(n.unsignedIntValue==self.selected||[prefs boolForKey:@"syncShade"])
  [controller shade:n.unsignedIntValue opacity:slider.doubleValue warm:NO];
}
#import "PaperPanel.h"
-(void)brightness{
 NSWindow *shade=controller.shades[self.displayKey];
 NSSlider *slider=[NSSlider sliderWithValue:shade.alphaValue minValue:0 maxValue:.6 target:self action:@selector(dim:)];
 slider.frame=NSMakeRect(20,self.y,328,30);slider.continuous=NO;
 slider.accessibilityLabel=L(@"Dimming");[self.canvas addSubview:slider];self.y+=35;
}
-(void)saveProfile:(NSButton *)sender{
 Display d=self.selected;
 if(!sender.enabled||controller.pending)return;
 if(CGDisplayIsOnline(d)&&[key(d) isEqual:self.displayKey])[controller saveTarget:d];
 [self reload];
}
-(void)profileControls:(Display)d{
 NSString *identifier=ruleKey(d);
 NSDictionary *saved=identifier?rules()[identifier]:nil;
 NSDictionary *mode=modeInfo(current(d));
 NSData *edid=profile(d);
 BOOL ready=confirmedProfile(d,edid,saved);
 BOOL matchesSaved=sameTarget(saved,edid,mode);
 BOOL changed=saved&&validMode(mode)&&!matchesSaved;
 NSString *title=saved?L(@"Saved profile"):L(@"No saved profile");
 [self text:title frame:NSMakeRect(20,self.y,160,19) size:12 bold:YES];
 if(changed){
  NSTextField *warning=[self text:L(@"● Changes not saved") frame:NSMakeRect(177,self.y,171,19) size:12 bold:YES];
  warning.alignment=NSTextAlignmentRight;warning.textColor=NSColor.systemOrangeColor;
 }
 self.y+=19;
 NSDictionary *summary=saved?saved[@"mode"]:mode;
 NSString *detail=(saved||ready)&&validMode(summary)
  ?fmt(@"%@ · %@%@",sizeTitle(summary),rateText([summary[@"hz"] doubleValue]),scaledMode(summary)?@" · HiDPI":@"")
  :L(@"Import and test an EDID to save a profile.");
 [self text:detail frame:NSMakeRect(20,self.y,328,19) size:12 bold:NO].textColor=NSColor.secondaryLabelColor;
 self.y+=20;
 NSButton *save=[NSButton buttonWithTitle:L(@"Save Current Profile") image:glyph(@"square.and.arrow.down")
                                   target:self action:@selector(saveProfile:)];
 save.bezelStyle=NSBezelStyleRounded;save.controlSize=NSControlSizeLarge;
 save.frame=NSMakeRect(14,self.y,340,40);
 save.enabled=ready&&validMode(mode)&&!matchesSaved&&!CGDisplayIsInMirrorSet(d);
 if(!ready)save.toolTip=L(@"Import the EDID and confirm it with Test EDID before saving.");
 else if(matchesSaved)save.toolTip=L(@"The current mode is already saved.");
 else if(!save.enabled)save.toolTip=L(@"Connect one uniquely identifiable display in extended mode.");
 else save.toolTip=modeTitle(mode);
 save.accessibilityHelp=save.toolTip;
 [self.canvas addSubview:save];self.y+=45;
}
-(void)header:(NSString *)title{
 __weak DKPanel *weak=self;
 BOOL back=self.path.count>0;
 if(back){
  DKButton *b=[self make:@"" icon:@"chevron.left" frame:NSMakeRect(10,9,30,30) action:^{
   [weak.path removeLastObject];[weak reload];
  }];
  b.accessibilityLabel=L(@"Back");
 }
 [self text:title frame:NSMakeRect(back?43:20,13,back?305:250,26) size:back?16:19 bold:YES];
 if(!back&&!self.settings){
  DKButton *gear=[self make:@"" icon:@"gearshape" frame:NSMakeRect(279,8,34,32) action:^{[weak openSettings];}];
  gear.accessibilityLabel=L(@"Settings");gear.toolTip=L(@"Settings");
  DKButton *quit=[self make:@"" icon:@"power" frame:NSMakeRect(316,8,34,32) action:^{[controller quitWithoutApplying];}];
  quit.toolTip=L(@"Quit DisplayKit");quit.accessibilityLabel=quit.toolTip;
  quit.accessibilityHelp=L(@"Quit without saving or applying profiles.");
  [quit enableQuitHover];
 }
 self.y=48;
}
-(void)reload{
 (void)self.view;
 if(controller.pending)return;
 NSArray *ids=screens();
 NSString *wanted=[prefs stringForKey:@"panel.display"];
 Display d=0;
 for(NSNumber *num in ids){
  Display candidate=num.unsignedIntValue;
  if(!d||(!CGDisplayIsBuiltin(candidate)&&CGDisplayIsBuiltin(d)))d=candidate;
  if([key(candidate) isEqual:wanted]){d=candidate;break;}
 }
 if([ids containsObject:@(self.selected)]&&[key(self.selected) isEqual:wanted])d=self.selected;
 if(self.selected!=d)[self.path removeAllObjects];
 self.selected=d;self.displayKey=d?key(d):nil;
 NSMenu *root=[NSMenu new];
 [controller menuNeedsUpdate:root];
 self.model=root;
 NSMenu *display=d?[root itemWithTitle:fmt(@"%@  ·  %u",nameOf(d),d)].submenu:nil;
 NSMenu *automation=[root itemWithTitle:L(@"Apply and Quit")].submenu;
 NSMenu *layouts=[root itemWithTitle:L(@"Desktop Profiles")].submenu;
 NSDictionary *groups=@{L(@"Paper Mode"):root,L(@"Display Options"):display?:[NSMenu new],
  L(@"Displays"):root,L(@"Automation"):automation?:[NSMenu new],L(@"Keyboard Shortcuts"):layouts?:[NSMenu new],
  L(@"General"):root,L(@"More Options"):root};
 NSMenu *page=root;
 for(NSString *part in self.path){
  NSMenu *next=groups[part]?:[page itemWithTitle:part].submenu;
  if(!next&&page==root)next=[display itemWithTitle:part].submenu;
  if(!next){page=nil;break;}
  page=next;
 }
 if(!page){[self.path removeAllObjects];page=root;}
 CGFloat oldOffset=[self.path.lastObject isEqual:L(@"Paper Mode")]&&[self.canvas.identifier isEqual:@"paper"]?self.scroll.contentView.bounds.origin.y:0;
 self.canvas=[[DKCanvas alloc]initWithFrame:NSMakeRect(0,0,368,500)];
 self.scroll.documentView=self.canvas;
 NSString *title=self.path.lastObject;
 if(self.settings&&!title)self.y=10;else [self header:title?:@"DisplayKit"];
 __weak DKPanel *weak=self;
 if(!title&&self.settings){
  [self navigate:L(@"General") symbol:@"gearshape"];
  [self navigate:L(@"Automation") symbol:@"bolt"];
  [self navigate:L(@"Displays") symbol:@"display"];
  [self navigate:L(@"Keyboard Shortcuts") symbol:@"keyboard"];
  [self line];
  [self row:L(@"About DisplayKit") symbol:@"info.circle" next:NO action:^{[weak execute:[root itemWithTitle:L(@"About DisplayKit")]];}];
  [self note:@"DisplayKit 0.5.0 beta · © antoniocab · MIT"];
  [self row:@"GitHub" symbol:@"link" next:NO action:^{[NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:@"https://github.com/antoniocab/DisplayKit"]];}];
  [self row:L(@"Report an Issue") symbol:@"ladybug" next:NO action:^{[NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:@"https://github.com/antoniocab/DisplayKit/issues/new/choose"]];}];
  [self line];
  DKButton *quit=[self make:L(@"Quit DisplayKit") icon:@"power" frame:NSMakeRect(20,self.y,328,36) action:^{[controller quitWithoutApplying];}];
  quit.toolTip=L(@"Quit without saving or applying profiles.");quit.accessibilityHelp=quit.toolTip;
  [quit enableQuitHover];
  NSTextField *keys=[NSTextField labelWithString:@"⌘Q"];
  keys.frame=NSMakeRect(282,9,42,18);keys.alignment=NSTextAlignmentRight;
  keys.textColor=NSColor.secondaryLabelColor;keys.selectable=NO;[quit addSubview:keys];
  self.y+=36;
 }else if(!title){
  if(d)[self overview:ids];else [self note:L(@"No mode")];
  [self navigate:L(@"Desktop Profiles") symbol:@"square.3.layers.3d"];
  [self navigate:L(@"Virtual HiDPI Displays") symbol:@"rectangle.on.rectangle"];
  if([display itemWithTitle:@"EDID"])[self navigate:@"EDID" symbol:@"cpu"];
  if(display){
   [self navigate:L(@"Paper Mode") symbol:@"book"];
   [self navigate:L(@"Software Dimming and Tint") symbol:@"sun.max"];
   [self navigate:L(@"Picture in Picture") symbol:@"pip"];
   [self navigate:L(@"Display Options") symbol:@"display"];
  }
  [self navigate:L(@"Automation") symbol:@"bolt"];
  [self navigate:L(@"More Options") symbol:@"ellipsis.circle"];
  [self line];
  if([display itemWithTitle:L(@"Apply and Quit")])[self profileControls:d];
  NSMenuItem *apply=[automation itemWithTitle:L(@"Apply Now and Quit")];
  DKButton *primary=[self make:apply?L(@"Apply and Quit"):L(@"Configure Apply and Quit") icon:nil frame:NSMakeRect(16,self.y,336,42) action:^{
   if(apply)[weak execute:apply];
   else{if(display&&[display itemWithTitle:L(@"Apply and Quit")]){[weak.path addObject:L(@"Display Options")];[weak.path addObject:L(@"Apply and Quit")];}else [weak.path addObject:L(@"Automation")];[weak reload];}
  }];
  primary.primary=YES;primary.accessibilityLabel=primary.title;
  primary.font=[NSFont boldSystemFontOfSize:15];self.y+=44;
 }else if([title isEqual:L(@"Paper Mode")]){
  self.canvas.identifier=@"paper";[self paperPage];
 }else if([title isEqual:L(@"General")]){
  if([root itemWithTitle:L(@"Open at Login")]){
   NSMenuItem *item=[root itemWithTitle:L(@"Open at Login")];
   [self row:item.title symbol:item.state?@"checkmark.circle.fill":@"circle" next:NO action:^{[weak execute:item];}];
  }else [self note:L(@"Managed by Apply and Quit")];
  [self navigate:L(@"Language") symbol:@"globe"];
 }else if([title isEqual:L(@"Displays")]){
  for(NSArray *pair in scaleBackups()){
   unsigned v=[pair[0] unsignedIntValue],p=[pair[1] unsignedIntValue];
   NSString *model=scaleID(v,p);
   [self row:fmt(L(@"Restore Original Scaling · %@"),model) symbol:@"arrow.counterclockwise" next:NO action:^{
    NSDictionary *state=scaleLoad(v,p);
    if(!state)notice(scaleUnavailable());
    else applyScaling(v,p,state,state[@"original"],model);
    [weak reload];
   }];
  }
  for(NSNumber *num in ids)[self navigate:fmt(@"%@  ·  %u",nameOf(num.unsignedIntValue),num.unsignedIntValue) symbol:@"display"];
 }else{
  if(!self.settings&&[title isEqual:L(@"Software Dimming and Tint")])[self brightness];
  if([title isEqual:L(@"Keyboard Shortcuts")]){
   NSMenuItem *shortcut=page.itemArray.lastObject;
   if(shortcut)[self row:shortcut.title symbol:shortcut.state?@"checkmark.circle.fill":@"circle" next:NO action:^{[weak execute:shortcut];}];
  }else [self renderMenu:page];
 }
 CGFloat height=MIN(self.y+14,MAX(250,(controller.item.button.window.screen?:NSScreen.mainScreen).visibleFrame.size.height-55));
 self.canvas.frame=NSMakeRect(0,0,368,self.y+14);
 NSSize size=NSMakeSize(368,height);
 if(self.settings){
  self.preferences.title=L(@"Settings");NSPoint top=NSMakePoint(NSMinX(self.preferences.frame),NSMaxY(self.preferences.frame));
  [self.preferences setContentSize:size];
  if(self.preferences.visible)[self.preferences setFrameTopLeftPoint:top];
 }else self.popover.contentSize=size;
 [self.canvas scrollPoint:NSMakePoint(0,MIN(oldOffset,MAX(0,self.y+14-height)))];
 if(!NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion&&self.view.window.visible){
  self.canvas.alphaValue=.65;
  [NSAnimationContext runAnimationGroup:^(NSAnimationContext *ctx){ctx.duration=.12;self.canvas.animator.alphaValue=1;} completionHandler:nil];
 }
}
@end
