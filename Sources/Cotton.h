// A seamless, stationary weave in backing pixels. Build once, reuse across screens.
static float paperRandom(uint32_t *seed){
 *seed=*seed*1664525u+1013904223u;
 return (*seed>>8)/16777216.f;
}
enum { paperSide=512 };
static NSImage *paperTile(void){
 static NSImage *tile;
 static dispatch_once_t once;
 dispatch_once(&once,^{
  int n=paperSide;
  NSMutableData *field=[NSMutableData dataWithLength:n*n*sizeof(float)];
  float *density=field.mutableBytes;
  uint32_t seed=47;
  // Overlapping tapered strands with a slight bend and variable length.
  for(int i=0;i<12500;i++){
   float x=n*paperRandom(&seed),y=n*paperRandom(&seed),angle=6.283185f*paperRandom(&seed);
   float length=6+34*paperRandom(&seed),bend=(paperRandom(&seed)-.5f)*.04f;
   float strength=(paperRandom(&seed)-.5f)*142;
   for(int j=0;j<length;j++){
    float a=strength*sinf(3.141593f*j/length);
    int ix=floorf(x),iy=floorf(y);
    float dx=x-ix,dy=y-iy;
    for(int u=0;u<=1;u++)for(int v=0;v<=1;v++)
     density[((iy+v)&(n-1))*n+((ix+u)&(n-1))]+=a*(u?dx:1-dx)*(v?dy:1-dy);
    x+=cosf(angle);y+=sinf(angle);angle+=bend;
   }
  }
  NSBitmapImageRep *rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:NULL pixelsWide:n pixelsHigh:n
    bitsPerSample:8 samplesPerPixel:1 hasAlpha:NO isPlanar:NO colorSpaceName:NSCalibratedWhiteColorSpace bytesPerRow:n bitsPerPixel:8];
  unsigned char *pixels=rep.bitmapData;
  for(int i=0;i<n*n;i++){
   float grain=128+96*(paperRandom(&seed)-.5f)+density[i];
   pixels[i]=fminf(255,fmaxf(0,grain));
  }
  tile=[[NSImage alloc]initWithSize:NSMakeSize(n,n)];[tile addRepresentation:rep];
 });
 return tile;
}
