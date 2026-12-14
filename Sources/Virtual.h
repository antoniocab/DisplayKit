// Private CoreGraphics classes. A virtual display lives as long as its owner.
@interface CGVirtualDisplayDescriptor:NSObject
@property(strong) dispatch_queue_t queue;
@property(copy) NSString *name;
@property unsigned maxPixelsWide,maxPixelsHigh,vendorID,productID,serialNum;
@property CGSize sizeInMillimeters;
@property CGPoint redPrimary,bluePrimary,greenPrimary,whitePoint;
@end
@interface CGVirtualDisplaySettings:NSObject
@property unsigned hiDPI;
@property(copy) NSArray *modes;
@end
@interface CGVirtualDisplayMode:NSObject
-(instancetype)initWithWidth:(unsigned)width height:(unsigned)height refreshRate:(double)hz;
@end
@interface CGVirtualDisplay:NSObject
@property(readonly) Display displayID;
-(instancetype)initWithDescriptor:(CGVirtualDisplayDescriptor *)desc;
-(BOOL)applySettings:(CGVirtualDisplaySettings *)settings;
@end
static CGVirtualDisplay *createVirtual(unsigned w,unsigned h,double hz,unsigned serial){
 if(w<320||h<240||w>4096||h>4096||!isfinite(hz)||hz<24||hz>240)return nil;
 @try{
  CGVirtualDisplayDescriptor *desc=[CGVirtualDisplayDescriptor new];
  desc.queue=dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0);
  desc.name=fmt(@"DisplayKit %u × %u",w,h);
  desc.maxPixelsWide=w*2;desc.maxPixelsHigh=h*2;
  desc.vendorID=0x444b;desc.productID=1;desc.serialNum=serial;
  desc.sizeInMillimeters=CGSizeMake(w*.25,h*.25);
  desc.redPrimary=CGPointMake(.64,.33);desc.greenPrimary=CGPointMake(.3,.6);
  desc.bluePrimary=CGPointMake(.15,.06);desc.whitePoint=CGPointMake(.3127,.329);
  CGVirtualDisplay *v=[[CGVirtualDisplay alloc]initWithDescriptor:desc];
  CGVirtualDisplaySettings *settings=[CGVirtualDisplaySettings new];
  settings.hiDPI=1;
  settings.modes=@[[[CGVirtualDisplayMode alloc]initWithWidth:w height:h refreshRate:hz]];
  if([v applySettings:settings])return v;
 }@catch(NSException *e){NSLog(@"%@",e.reason);}
 return nil;
}
