#import "../Sources/Hardware.h"
typedef void (^Action)(void);
#import "../Sources/Paper.h"
#include <assert.h>

int main(void){@autoreleasepool{
 NSArray *times=paperSchedule();
 assert(paperValidSchedule(times));
 assert(paperAt(times,0)==5&&paperAt(times,479)==5&&paperAt(times,480)==1);
 assert(paperAt(times,1140)==3&&paperAt(times,1290)==4&&paperAt(times,1380)==5);
 NSMutableArray *bad=[times mutableCopy];
 bad[1]=bad[0];assert(!paperValidSchedule(bad));
 bad[1]=@[@500,@7];assert(!paperValidSchedule(bad));
 bad[1]=@[@1440,@0];assert(!paperValidSchedule(bad));
 assert(!paperValidSchedule(@[]));
 assert(paperNames().count==7&&paperControls().count==5);
 for(int i=0;i<7;i++){
  assert([paperValues(@{},i) isEqual:paperDefaults(i)]);
  assert(paperIndex(@{@"preset":@(i)},NSDate.date)==i);
 }
 NSDictionary *custom=@{@"1":@[@110,@(-1),@42]};
 NSArray *limits=@[@100,@0,@100,@100,@25];
 NSArray *modern=paperValues(@{@"1":@[@110,@(-1),@120,@130,@(-5)]},1);
 NSArray *expected=@[@100,@0,@100,@100,@0];assert([modern isEqual:expected]);
 float m[20];[paperMatrix(0,0,0) getValue:m size:sizeof(m)];
 for(int i=0;i<20;i++)assert(m[i]==(i%6==0?1:0));
 [paperMatrix(.6,.25,.1) getValue:m size:sizeof(m)];
 assert(m[0]>m[6]&&m[6]>m[12]&&m[12]>0&&m[18]==1&&m[4]>0);
 assert([paperDefaults(1)[3] intValue]==100&&[paperDefaults(2)[3] intValue]==0);
 assert([paperValues(custom,1) isEqual:limits]);
 assert([paperValues(custom,2) isEqual:paperDefaults(2)]);
 assert(paperTile()&&paperTile()==paperTile()&&paperTile().size.width==512);
 DKPaperView *view=[[DKPaperView alloc]initWithFrame:NSMakeRect(0,0,64,64)];
 view.preset=1;view.values=paperDefaults(1);
 NSBitmapImageRep *bitmap=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:NULL pixelsWide:64 pixelsHigh:64
   bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
 [NSGraphicsContext saveGraphicsState];
 NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
 [view drawRect:view.bounds];
 [NSGraphicsContext restoreGraphicsState];
 NSColor *pixel=[bitmap colorAtX:1 y:1];
 assert(pixel.alphaComponent>.15&&pixel.alphaComponent<.35&&pixel.redComponent>pixel.blueComponent);
 BOOL grain=NO;
 for(int x=2;x<64;x++)if([bitmap colorAtX:x y:1].redComponent!=pixel.redComponent)grain=YES;
 assert(grain);
 puts("Paper presets, schedule, clamping, tile and compositing passed");
}return 0;}
