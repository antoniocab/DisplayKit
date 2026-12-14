#import <ScreenCaptureKit/ScreenCaptureKit.h>
#import <AVFoundation/AVFoundation.h>
@interface Preview:NSObject<SCStreamOutput,SCStreamDelegate,NSWindowDelegate>
@property(strong) SCStream *stream;
@property(strong) AVSampleBufferDisplayLayer *layer;
@property(strong) NSWindow *window;
@property BOOL closed,flipped;
@property int rotation;
@property CGRect crop;
@end
@implementation Preview
-(void)transformVideo{
 CGFloat angle=self.rotation*M_PI_2;
 CGSize size=self.window.contentView.bounds.size;
 CGFloat scale=(self.rotation%2&&size.width&&size.height)?MIN(size.height/size.width,size.width/size.height):1;
 self.layer.transform=CATransform3DScale(CATransform3DMakeRotation(angle,0,0,1),self.flipped?-scale:scale,scale,1);
}
-(void)windowDidResize:(NSNotification *)n{[self transformVideo];}
-(void)start:(Display)d fps:(int)fps cursor:(BOOL)cursor{
 if(!CGPreflightScreenCaptureAccess()&&!CGRequestScreenCaptureAccess()){
  notice(L(@"Allow screen recording in Privacy & Security, then reopen DisplayKit."));return;
 }
 [SCShareableContent getShareableContentExcludingDesktopWindows:NO onScreenWindowsOnly:YES completionHandler:^(SCShareableContent *content,NSError *error){
  dispatch_async(dispatch_get_main_queue(),^{
   if(self.closed)return;
   SCDisplay *display=nil;
   for(SCDisplay *s in content.displays)if(s.displayID==d)display=s;
   SCContentFilter *filter=nil;NSString *title=nil;
   if(d){
    if(!display){notice(error.localizedDescription?:L(@"Display not found."));return;}
    NSMutableArray *excluded=[NSMutableArray array];
    for(SCRunningApplication *app in content.applications)
     if(app.processID==getpid())[excluded addObject:app];
    filter=[[SCContentFilter alloc]initWithDisplay:display excludingApplications:excluded exceptingWindows:@[]];
    title=nameOf(d);
   }else{
    NSPopUpButton *picker=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(0,0,400,28) pullsDown:NO];
    for(SCWindow *w in content.windows){
     if(w.windowLayer||!w.owningApplication||w.owningApplication.processID==getpid()||CGRectIsEmpty(w.frame))continue;
     [picker addItemWithTitle:fmt(@"%u · %@   %@",w.windowID,w.owningApplication.applicationName,w.title?:@"")];
     picker.lastItem.representedObject=w;
    }
    if(!picker.numberOfItems){notice(error.localizedDescription?:L(@"No windows available."));return;}
    NSAlert *a=[NSAlert new];a.messageText=L(@"Choose a Window to Capture");a.accessoryView=picker;
    [a addButtonWithTitle:L(@"Open")];[a addButtonWithTitle:L(@"Cancel")];
    [NSApp activateIgnoringOtherApps:YES];
    if([a runModal]!=NSAlertFirstButtonReturn||self.closed)return;
    filter=[[SCContentFilter alloc]initWithDesktopIndependentWindow:picker.selectedItem.representedObject];
    title=picker.selectedItem.title;
   }
   SCStreamConfiguration *cfg=[SCStreamConfiguration new];
   CGSize size=filter.contentRect.size;
   if(!CGRectIsEmpty(self.crop)){
    CGRect region=CGRectIntersection((CGRect){CGPointZero,size},self.crop);
    if(CGRectIsEmpty(region)){notice(L(@"The crop region is outside the display."));return;}
    cfg.sourceRect=region;size=region.size;
   }
   if(size.width<2||size.height<2){notice(L(@"The selected area is too small."));return;}
   double scale=MIN(filter.pointPixelScale,1920./MAX(size.width,size.height));
   cfg.width=MAX(2,((int)(size.width*scale))&~1);cfg.height=MAX(2,((int)(size.height*scale))&~1);
   cfg.showsCursor=cursor;cfg.minimumFrameInterval=CMTimeMake(1,fps);
   self.stream=[[SCStream alloc]initWithFilter:filter configuration:cfg delegate:self];
   self.layer=[AVSampleBufferDisplayLayer new];
   NSError *err=nil;
   if(![self.stream addStreamOutput:self type:SCStreamOutputTypeScreen sampleHandlerQueue:dispatch_get_main_queue() error:&err]){
    notice(err.localizedDescription);return;
   }
   self.window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,560,MIN(560,560.*cfg.height/cfg.width)) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
   self.window.releasedWhenClosed=NO;self.window.delegate=self;
   self.window.title=title;self.window.level=NSFloatingWindowLevel;
   self.window.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
   self.window.contentView.wantsLayer=YES;
   self.layer.frame=self.window.contentView.bounds;
   self.layer.autoresizingMask=kCALayerWidthSizable|kCALayerHeightSizable;
   [self.window.contentView.layer addSublayer:self.layer];
   [self.window center];[self.window makeKeyAndOrderFront:nil];
   [self.stream startCaptureWithCompletionHandler:^(NSError *err){
    if(err)dispatch_async(dispatch_get_main_queue(),^{[self stop];notice(err.localizedDescription);});
   }];
  });
 }];
}
-(void)stream:(SCStream *)s didOutputSampleBuffer:(CMSampleBufferRef)b ofType:(SCStreamOutputType)t{
 if(!self.closed&&CMSampleBufferGetImageBuffer(b)&&self.layer.sampleBufferRenderer.readyForMoreMediaData)
  [self.layer.sampleBufferRenderer enqueueSampleBuffer:b];
}
-(void)stream:(SCStream *)s didStopWithError:(NSError *)error{
 dispatch_async(dispatch_get_main_queue(),^{if(!self.closed){[self stop];notice(error.localizedDescription);}});
}
-(void)windowWillClose:(NSNotification *)n{self.closed=YES;[self.stream stopCaptureWithCompletionHandler:nil];self.stream=nil;}
-(void)stop{self.closed=YES;[self.window close];}
@end
