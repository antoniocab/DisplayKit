// Experimental private QuartzCore functionality. No persistent display changes.
// The filter is owned by a single transparent window, never by the display.
#import <QuartzCore/QuartzCore.h>
@protocol DKFilterFactory
+(id)filterWithType:(NSString *)type;
@end

static NSValue *paperMatrix(double warmth,double matte,double dim){
 // Scale each channel, keeping black black. The matte finish compresses the
 // white point and lifts shadows slightly, independently of screen dimming.
 double ceiling=(1-.36*matte)*(1-dim),floor=.028*matte*(1-dim);
 float matrix[20]={};
 double channel[]={1,1-.94*pow(warmth,1.8),pow(1-warmth,2.1)};
 for(int i=0;i<3;i++){
  matrix[6*i]=(ceiling-floor)*channel[i];
  matrix[5*i+4]=floor*channel[i];
 }
 matrix[18]=1;
 return [NSValue valueWithBytes:matrix objCType:"{CAColorMatrix=ffffffffffffffffffff}"];
}
static CALayer *paperBackdrop(NSWindow *window,NSView *host,CALayer *existing,NSArray *values){
 @try{
  Class<DKFilterFactory> factory=NSClassFromString(@"CAFilter");
  if(![(id)factory respondsToSelector:@selector(filterWithType:)]||
     ![window respondsToSelector:NSSelectorFromString(@"setCanHostLayersInWindowServer:")])return nil;
  CALayer *layer=existing?:[NSClassFromString(@"CABackdropLayer") layer];
  if(!layer)return nil;
  if(!existing){
   [window setValue:@YES forKey:@"canHostLayersInWindowServer"];
   host.wantsLayer=YES;host.layerUsesCoreImageFilters=NO;
   [layer setValue:@YES forKey:@"windowServerAware"];
   [layer setValue:@1 forKey:@"scale"];
   [layer setValue:@NO forKey:@"allowsInPlaceFiltering"];
   layer.autoresizingMask=kCALayerWidthSizable|kCALayerHeightSizable;
  }
  id saturation=[factory filterWithType:@"colorSaturate"];
  id tint=[factory filterWithType:@"colorMatrix"];
  if(!saturation||!tint)return nil;
  [saturation setValue:@(1-[values[3] doubleValue]/100.) forKey:@"inputAmount"];
  [tint setValue:paperMatrix([values[0] doubleValue]/100.,[values[4] doubleValue]/100.,
                            [values[1] doubleValue]/100.) forKey:@"inputColorMatrix"];
  layer.frame=host.bounds;
  layer.filters=@[saturation,tint];
  if(!existing)[host.layer insertSublayer:layer atIndex:0];
  return layer;
 }@catch(NSException *exception){return nil;}
}
