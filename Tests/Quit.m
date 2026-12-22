// Run in a logged-in macOS session with an empty temporary profile directory.
// Do not start the controller, register automation or create real virtual displays.
#define DISPLAYKIT_TESTS 1
#define main DisplayKitMain
#import "../Sources/DisplayKit.m"
#undef main
#include <assert.h>

static int exits,prompts;
static BOOL acceptQuit;
@interface TestApplication:NSApplication
@end
@implementation TestApplication
-(void)terminate:(id)sender{exits++;}
@end
@interface TestController:Controller
@end
@implementation TestController
-(BOOL)confirmVirtualQuit{prompts++;return acceptQuit;}
@end

static void keyPress(NSEventModifierFlags flags){
 NSEvent *event=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags
    timestamp:0 windowNumber:0 context:nil characters:@"q" charactersIgnoringModifiers:@"q" isARepeat:NO keyCode:kVK_ANSI_Q];
 [NSApp sendEvent:event];
}
int main(int argc,char **argv){@autoreleasepool{
 assert(argc==2);
 [TestApplication sharedApplication];
 controller=[TestController new];controller.virtuals=[NSMutableDictionary dictionary];
 [controller installQuitShortcut];
 for(int i=0;i<2;i++){
  DKPanel *panel=[DKPanel new];panel.settings=i;
  [panel reload];
  DKButton *quit=nil;
  for(NSView *view in panel.canvas.subviews)
   if([view isKindOfClass:DKButton.class]&&[(DKButton *)view powerIcon])quit=(DKButton *)view;
  assert(quit&&quit.powerIcon.image);
  [quit mouseEntered:[NSEvent new]];assert([quit.powerIcon.contentTintColor isEqual:NSColor.systemRedColor]);
  [quit mouseExited:[NSEvent new]];assert([quit.powerIcon.contentTintColor isEqual:NSColor.labelColor]);
  [quit performClick:nil];assert(exits==i+1&&prompts==0);
 }
 keyPress(NSEventModifierFlagCommand|NSEventModifierFlagShift);assert(exits==2);
 keyPress(NSEventModifierFlagCommand);assert(exits==3);
 controller.pending=YES;keyPress(NSEventModifierFlagCommand);assert(exits==3);
 controller.pending=NO;controller.virtuals[@0]=@YES;
 [controller quitWithoutApplying];assert(exits==3&&prompts==1);
 acceptQuit=YES;[controller quitWithoutApplying];assert(exits==4&&prompts==2);
 assert(!rules().count&&!jobEnabled());
 puts("Quit buttons, hover, local shortcut and virtual display confirmation passed");
}return 0;}
