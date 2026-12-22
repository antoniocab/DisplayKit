// Display strings are presentation only. Always select a real CoreGraphics mode.
static NSString *rateText(double hz){
 if(hz<=0)return @"Auto";
 if(fabs(hz-round(hz))<0.01)return fmt(@"%.0f Hz",hz);
 NSString *n=fmt(@"%.3f",hz);
 while([n hasSuffix:@"0"])n=[n substringToIndex:n.length-1];
 return [n stringByAppendingString:@" Hz"];
}
static BOOL scaledMode(NSDictionary *m){
 return [m[@"pixelsWide"] integerValue]>[m[@"width"] integerValue];
}
static BOOL equalSize(NSDictionary *a,NSDictionary *b){
 return [a[@"width"] isEqual:b[@"width"]]&&[a[@"height"] isEqual:b[@"height"]];
}
static NSString *sizeTitle(NSDictionary *m){
 return fmt(@"%@ × %@",m[@"width"],m[@"height"]);
}
// Prefer the same logical resolution and rate when moving between density groups.
static NSArray *choices(NSArray *input,NSDictionary *active,BOOL hi,BOOL rates){
 NSMutableDictionary *unique=[NSMutableDictionary dictionary];
 double hz=[active[@"hz"] doubleValue];
 for(NSDictionary *m in input){
  if(!validMode(m)||scaledMode(m)!=hi)continue;
  if(rates&&(!equalSize(m,active)||![m[@"pixelsWide"] isEqual:active[@"pixelsWide"]]||
    ![m[@"pixelsHigh"] isEqual:active[@"pixelsHigh"]]))continue;
  NSString *k=rates?rateText([m[@"hz"] doubleValue]):sizeTitle(m);
  NSDictionary *prior=unique[k];
  if(!prior||[m isEqual:active]||(![prior isEqual:active]&&
     fabs([m[@"hz"] doubleValue]-hz)<fabs([prior[@"hz"] doubleValue]-hz)))unique[k]=m;
 }
 return [unique.allValues sortedArrayUsingComparator:^NSComparisonResult(NSDictionary *a,NSDictionary *b){
  if(rates)return [b[@"hz"] compare:a[@"hz"]];
  NSComparisonResult order=[b[@"width"] compare:a[@"width"]];
  return order?:[b[@"height"] compare:a[@"height"]];
 }];
}
static NSDictionary *densityTarget(NSArray *options,NSDictionary *active){
 NSDictionary *best=nil;double score=INFINITY;
 for(NSDictionary *m in options){
  double dw=log([m[@"width"] doubleValue]/[active[@"width"] doubleValue]);
  double dh=log([m[@"height"] doubleValue]/[active[@"height"] doubleValue]);
  double distance=dw*dw+dh*dh+4*(dw-dh)*(dw-dh);
  if(distance<score){score=distance;best=m;}
 }
 return best;
}
